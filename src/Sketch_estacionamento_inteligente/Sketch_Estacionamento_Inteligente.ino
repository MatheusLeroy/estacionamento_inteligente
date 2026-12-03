#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo cancelaEntrada;

const int NUM_VAGAS = 4;

// Sensores TCRT5000 (4 vagas + 1 saída)
const int sensorVaga[NUM_VAGAS] = {A3, A2, A1, A0};
const int pinoSensorSaida = A4;

// LEDs de sinalização
const int ledVermelho[NUM_VAGAS] = {22, 26, 30, 34};
const int ledVerde[NUM_VAGAS]    = {24, 28, 32, 36};

// Entrada (Servo + Sensor Ultrassônico)
const int pinoServo = 9;
const int pinoTrig  = 10;
const int pinoEcho  = 11;

// --- PARÂMETROS DE CALIBRAÇÃO ---
const int limiteVaga       = 600; // Abaixo = vaga ocupada
const int limiteSaida      = 600; // Acima = carro na saída (mantido como estava)
const int distanciaEntrada = 10;  // cm
const int anguloFechado    = 90;
const int anguloAberto     = 180;

// --- TEMPOS (ms) ---
const unsigned long tempoDebounce     = 500;
const unsigned long tempoFechaCancela = 1500;
const unsigned long tempoMsgCheckout  = 4000; // quanto tempo o "checkout" fica na tela
const unsigned long tempoRearmeSaida  = 1000; // evita contar o mesmo carro 2 vezes
const unsigned long tempoRodizio      = 2000;
// --------------------------------

// Cancela de entrada
bool cancelaAberta = false;
unsigned long ultimaPresencaEntrada = 0;

// Vagas
bool vagaOcupada[NUM_VAGAS]     = {false};
bool leituraAnterior[NUM_VAGAS] = {false};
unsigned long mudouEm[NUM_VAGAS]        = {0};
unsigned long inicioOcupacao[NUM_VAGAS] = {0};

// Fila de vagas liberadas aguardando passar pela saída
const int TAM_FILA = 8;
int filaVaga[TAM_FILA];
unsigned long filaDuracao[TAM_FILA];  // em segundos
int filaTam = 0;

// Sensor de saída
bool saidaAtiva = false;
unsigned long ultimoDisparoSaida = 0;

// Checkout mostrado na tela
bool mostrandoCheckout = false;
int checkoutVaga = 0;
unsigned long checkoutDuracao = 0;
unsigned long checkoutInicio = 0;

void escreveLinha(int linha, const char* txt) {
  char buf[17];
  snprintf(buf, sizeof(buf), "%-16s", txt);
  lcd.setCursor(0, linha);
  lcd.print(buf);
}

void empilhaLiberada(int vaga, unsigned long duracao) {
  if (filaTam == TAM_FILA) {                 // fila cheia: descarta a mais antiga
    for (int k = 1; k < TAM_FILA; k++) {
      filaVaga[k - 1] = filaVaga[k];
      filaDuracao[k - 1] = filaDuracao[k];
    }
    filaTam--;
  }
  filaVaga[filaTam] = vaga;
  filaDuracao[filaTam] = duracao;
  filaTam++;
}

int medirDistancia() {
  digitalWrite(pinoTrig, LOW);
  delayMicroseconds(2);
  digitalWrite(pinoTrig, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinoTrig, LOW);

  long duracao = pulseIn(pinoEcho, HIGH, 30000);
  if (duracao == 0) return 999;
  return duracao * 0.034 / 2;
}

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  lcd.backlight();
  

  cancelaEntrada.attach(pinoServo);
  cancelaEntrada.write(anguloFechado);

  pinMode(pinoTrig, OUTPUT);
  pinMode(pinoEcho, INPUT);

  for (int i = 0; i < NUM_VAGAS; i++) {
    pinMode(ledVermelho[i], OUTPUT);
    pinMode(ledVerde[i], OUTPUT);
  }

  escreveLinha(0, "Estacionamento");
  escreveLinha(1, "Inteligente");
  delay(1500);
  lcd.clear();
}

void loop() {
  unsigned long agora = millis();
  int vagasLivres = 0;
  int vagasOcupadas = 0;
  char texto[17];

  // 1. Vagas: debounce + cronômetro + LEDs + contagem
  for (int i = 0; i < NUM_VAGAS; i++) {
    bool lendo = analogRead(sensorVaga[i]) < limiteVaga;

    if (lendo != leituraAnterior[i]) {
      leituraAnterior[i] = lendo;
      mudouEm[i] = agora;
    }

    if (lendo != vagaOcupada[i] && agora - mudouEm[i] >= tempoDebounce) {
      vagaOcupada[i] = lendo;

      if (lendo) {
        inicioOcupacao[i] = agora;
        Serial.print("Vaga "); Serial.print(i + 1);
        Serial.println(" ocupada");
      } else {
        // Vaga liberada: guarda o tempo e espera o carro passar na saída
        unsigned long duracao = (agora - inicioOcupacao[i]) / 1000;
        empilhaLiberada(i, duracao);
        Serial.print("Vaga "); Serial.print(i + 1);
        Serial.println(" desocupada, aguardando saida");
      }
    }

    if (vagaOcupada[i]) {
      digitalWrite(ledVermelho[i], HIGH);
      digitalWrite(ledVerde[i], LOW);
      vagasOcupadas++;
    } else {
      digitalWrite(ledVermelho[i], LOW);
      digitalWrite(ledVerde[i], HIGH);
      vagasLivres++;
    }
  }

  // 2. Sensor de saída: só conta se houver vaga liberada na fila
  bool saidaLendo = analogRead(pinoSensorSaida) > limiteSaida;

  if (saidaLendo && !saidaAtiva && agora - ultimoDisparoSaida >= tempoRearmeSaida) {
    ultimoDisparoSaida = agora;
    if (filaTam > 0) {
      checkoutVaga    = filaVaga[0];
      checkoutDuracao = filaDuracao[0];
      for (int k = 1; k < filaTam; k++) {    // remove o primeiro da fila
        filaVaga[k - 1] = filaVaga[k];
        filaDuracao[k - 1] = filaDuracao[k];
      }
      filaTam--;
      mostrandoCheckout = true;
      checkoutInicio = agora;

      Serial.print("Checkout: vaga "); Serial.print(checkoutVaga + 1);
      Serial.print(" liberada, permanencia ");
      Serial.print(checkoutDuracao); Serial.println(" s");
    }
    // fila vazia: movimento na saída é ignorado (nenhum carro saiu de vaga)
  }
  saidaAtiva = saidaLendo;

  // 3. Cancela de entrada (sem delay)
  int distancia = medirDistancia();
  bool carroNaEntrada = (distancia > 0 && distancia <= distanciaEntrada);

  if (!cancelaAberta) {
    if (carroNaEntrada && vagasLivres > 0) {
      cancelaEntrada.write(anguloAberto);
      cancelaAberta = true;
      ultimaPresencaEntrada = agora;
    }
  } else {
    if (carroNaEntrada) ultimaPresencaEntrada = agora;
    if (agora - ultimaPresencaEntrada >= tempoFechaCancela) {
      cancelaEntrada.write(anguloFechado);
      cancelaAberta = false;
    }
  }

  // 4. LCD
  if (mostrandoCheckout && agora - checkoutInicio < tempoMsgCheckout) {
    // Tela de "checkout": vaga liberada + tempo de permanência
    snprintf(texto, sizeof(texto), "Vaga %d liberada", checkoutVaga + 1);
    escreveLinha(0, texto);
    snprintf(texto, sizeof(texto), "Tempo: %02lu:%02lu",
             checkoutDuracao / 60, checkoutDuracao % 60);
    escreveLinha(1, texto);
  } else {
    mostrandoCheckout = false;

    // Linha 1: situação geral
    if (carroNaEntrada && vagasLivres == 0) {
      escreveLinha(0, "SEM VAGAS!");
    } else if (vagasLivres == 0) {
      escreveLinha(0, "LOTADO!");
    } else {
      snprintf(texto, sizeof(texto), "Livres: %d", vagasLivres);
      escreveLinha(0, texto);
    }

    // Linha 2: rodízio contagem / tempo de cada vaga ocupada
    int slot = (int)((agora / tempoRodizio) % (vagasOcupadas + 1));

    if (slot == 0) {
      snprintf(texto, sizeof(texto), "Ocupadas: %d/%d", vagasOcupadas, NUM_VAGAS);
      escreveLinha(1, texto);
    } else {
      int contador = 0;
      for (int i = 0; i < NUM_VAGAS; i++) {
        if (vagaOcupada[i] && ++contador == slot) {
          unsigned long seg = (agora - inicioOcupacao[i]) / 1000;
          snprintf(texto, sizeof(texto), "Vaga %d  %02lu:%02lu",
                   i + 1, seg / 60, seg % 60);
          escreveLinha(1, texto);
          break;
        }
      }
    }
  }

  delay(50);
}