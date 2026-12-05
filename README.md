# Estacionamento Inteligente com Arduino

Sistema de estacionamento automatizado feito com Arduino Mega 2560. Um sensor ultrassônico detecta o carro na entrada e o servo motor abre a cancela se houver vaga livre. Quatro sensores TCRT5000 monitoram as vagas, e LEDs verdes e vermelhos mostram quais estão livres ou ocupadas. O sistema também cronometra o tempo de permanência de cada carro e, quando ele passa pelo sensor de saída, mostra no visor qual vaga foi liberada e por quanto tempo ficou ocupada, como se fosse um checkout.

> Projeto desenvolvido para a disciplina **Microprocessadores e Microcontroladores**, do curso de **Engenharia da Computação**, no **Centro Universitário UNA - Betim**, sob orientação do(a) professor(a) **André Rodrigues**.

## Integrantes

- Matheus Leroy(https://github.com/MatheusLeroy)
- Fabrício Soares(https://github.com/Fabricio-Bromatte)
- Henrique Teodoro(https://github.com/tEoSs023)

## Funcionalidades

- **Entrada automática:** o sensor ultrassônico detecta o carro a até 10 cm e o servo abre a cancela (180°) apenas se houver vaga livre. A cancela fecha 1,5 s depois que o carro sai da frente do sensor.
- **Monitoramento de 4 vagas:** cada vaga tem um sensor TCRT5000, um LED verde (livre) e um LED vermelho (ocupada).
- **Debounce:** a mudança de estado de uma vaga só é confirmada depois de 500 ms estável, evitando leituras falsas.
- **Cronômetro por vaga:** o sistema registra o instante em que cada carro estaciona e calcula o tempo de permanência.
- **Checkout na saída:** ao detectar um carro no sensor de saída, o visor mostra por 4 s a vaga liberada e o tempo que o carro ficou (`Vaga 3 liberada` / `Tempo: 05:12`). As vagas liberadas ficam numa fila (FIFO) até que o carro passe pela saída.
- **Visor LCD 16x2:** exibe o número de vagas livres, o total de ocupadas e o cronômetro de cada vaga ocupada, alternando a cada 2 s.
- **Sem travar o programa:** o fechamento da cancela e as telas do visor usam `millis()` em vez de `delay()`.
- **Monitor serial:** registra os eventos (vaga ocupada, desocupada, checkout) a 9600 baud.

## Como funciona

```mermaid
flowchart TD
    A["Liga o Arduino"] --> B["setup(): inicia LCD, servo, pinos e LEDs"]
    B --> C["loop() repete para sempre"]
    C --> D["1. Lê as 4 vagas: debounce, LEDs e cronômetro"]
    D --> E["2. Sensor de saída: mostra o checkout"]
    E --> F["3. Cancela de entrada: ultrassônico e servo"]
    F --> G["4. Atualiza o visor LCD"]
    G --> H["delay de 50 ms"]
    H --> C
```

Os fluxogramas detalhados de cada etapa e a explicação do código por tópicos estão em [`docs/explicacao_codigo_e_fluxogramas.pdf`](docs/explicacao_codigo_e_fluxogramas.pdf).

### Prioridade das mensagens no visor

| Prioridade | Situação | Mensagem |
|---|---|---|
| 1 | Checkout ativo (menos de 4 s desde a saída) | `Vaga X liberada` / `Tempo: mm:ss` |
| 2 | Carro na entrada e nenhuma vaga livre | `SEM VAGAS!` |
| 3 | Nenhuma vaga livre | `LOTADO!` |
| 4 | Situação normal | `Livres: X` / `Ocupadas: n/4` e cronômetro de cada vaga |

## Componentes utilizados

| Quantidade | Componente |
|---|---|
| 1 | Arduino Mega 2560 |
| 1 | Display LCD 16x2 com módulo I2C |
| 1 | Servo motor (cancela de entrada) |
| 1 | Sensor ultrassônico (entrada) |
| 5 | Sensores de refletância TCRT5000 (4 vagas + 1 saída) |
| 4 | LEDs vermelhos |
| 4 | LEDs verdes |
| 8 | Resistores para os LEDs |
| 1 | Protoboard e jumpers |

## Ligações (pinagem)

| Componente | Pino do Arduino Mega | Função |
|---|---|---|
| LCD 16x2 (módulo I2C) | SDA (20) e SCL (21) | Mostra mensagens e tempos |
| Servo motor | 9 | Cancela de entrada |
| Sensor ultrassônico (Trig) | 10 | Detecta o carro na entrada |
| Sensor ultrassônico (Echo) | 11 | Detecta o carro na entrada |
| TCRT5000, vaga 1 | A3 | Detecta carro na vaga 1 |
| TCRT5000, vaga 2 | A2 | Detecta carro na vaga 2 |
| TCRT5000, vaga 3 | A1 | Detecta carro na vaga 3 |
| TCRT5000, vaga 4 | A0 | Detecta carro na vaga 4 |
| TCRT5000, saída | A4 | Detecta o carro passando na saída |
| LEDs vermelhos (vagas 1 a 4) | 22, 26, 30, 34 | Vaga ocupada |
| LEDs verdes (vagas 1 a 4) | 24, 28, 32, 36 | Vaga livre |

Esquema elétrico: veja a pasta [Esquema elétrico](docs/esquema_eletrico.png).



## Bibliotecas necessárias

| Biblioteca | Como obter |
|---|---|
| `Wire` | Já vem com a Arduino IDE |
| `Servo` | Já vem com a Arduino IDE |
| `LiquidCrystal_I2C` | Instalar em **Sketch > Incluir Biblioteca > Gerenciar Bibliotecas** |

## Como executar

1. Monte o circuito conforme a tabela de ligações acima.
2. Instale a Arduino IDE e a biblioteca `LiquidCrystal_I2C`.
3. Clone ou baixe este repositório e abra o arquivo `src/Sketch_Estacionamento_Inteligente/Sketch_Estacionamento_Inteligente.ino`.
4. Em **Ferramentas > Placa**, selecione **Arduino Mega or Mega 2560**, e escolha a porta correta em **Ferramentas > Porta**.
5. Clique em **Carregar** (upload).
6. Abra o **Monitor Serial** a 9600 baud para acompanhar os eventos.

### Ajustes e calibração

Os parâmetros ficam no topo do código e podem ser alterados sem mexer na lógica:

| Parâmetro | Valor padrão | Descrição |
|---|---|---|
| `limiteVaga` | 600 | Leitura analógica abaixo desse valor significa vaga ocupada |
| `limiteSaida` | 600 | Leitura acima desse valor significa carro na saída |
| `distanciaEntrada` | 10 cm | Distância para detectar o carro na entrada |
| `anguloFechado` / `anguloAberto` | 90° / 180° | Posições da cancela |
| `tempoDebounce` | 500 ms | Estabilização da leitura das vagas |
| `tempoFechaCancela` | 1500 ms | Espera antes de fechar a cancela |
| `tempoMsgCheckout` | 4000 ms | Tempo da tela de checkout |
| `tempoRearmeSaida` | 1000 ms | Evita contar o mesmo carro duas vezes na saída |
| `tempoRodizio` | 2000 ms | Intervalo de alternância da segunda linha do visor |
| `NUM_VAGAS` | 4 | Número de vagas |

**Dicas:**

- Se o visor ligar mas não mostrar texto, ajuste o contraste no potenciômetro do módulo I2C. Se nada aparecer, o endereço do módulo pode ser `0x3F` em vez de `0x27` (linha `LiquidCrystal_I2C lcd(0x27, 16, 2);` no código).
- Se os sensores TCRT5000 não detectarem bem os carros, ajuste os limites `limiteVaga` e `limiteSaida` observando os valores de `analogRead` no monitor serial.

## Estrutura do repositório

```
estacionamento-inteligente/
├── README.md
├── LICENSE
├── src/
│   └── Sketch_Estacionamento_Inteligente/
│       └── Sketch_Estacionamento_Inteligente.ino
├── docs/
│   └── explicacao_codigo_e_fluxogramas.pdf
└── imagens/
```

## Demonstração

### Fotos da montagem

![Visão geral da montagem](imagens/vista_superior.jpeg)
![Vista de cima do circuito](imagens/montagem_superior.jpeg)
![Cancela](imagens/hcsr04_cancela.jpeg)
![Montagem](imagens/arduino_protoboard.jpeg)
![Maquete](imagens/maquete.jpeg)
![Leds e Sensores](imagens/montagem_ledesensoresTRCT5000.jpeg)
![Vagas](imagens/vagas.jpeg)

[Ver todas as fotos da pasta](imagens/)

## Licença

Este projeto está sob a licença MIT. Veja o arquivo [LICENSE](LICENSE) para mais detalhes.
