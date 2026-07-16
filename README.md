# Data Logger com STM32F103

Projeto desenvolvido em grupo para a disciplina de Sistemas Embarcados 2. O objetivo foi construir um data logger embarcado capaz de coletar dados de sensores, aplicar filtragem digital, registrar data e hora das amostras e salvar os registros em um cartão SD.

## Visão geral

O firmware foi desenvolvido no STM32CubeIDE para o microcontrolador STM32F103C8T6. A aplicação utiliza ADC com DMA para leitura dos sensores, filtros Butterworth para suavização dos sinais, RTC para carimbo de data e hora, FATFS para gravação em cartão SD e USB CDC para comunicação com o computador.

## Funcionalidades

- Leitura de 8 canais analógicos via ADC + DMA.
- Medição de tensão, corrente, temperatura e massa.
- Filtragem digital Butterworth de segunda ordem.
- Registro de amostras com timestamp.
- Gravação dos dados em arquivo `.txt` no cartão SD.
- Comunicação USB CDC para mensagens de status e comandos de calibração.

## Hardware utilizado

- STM32F103C8T6.
- Módulo de cartão SD.
- Circuitos de condicionamento para sensores analógicos.
- RTC para controle de data e hora.
- Interface USB para comunicação com o host.

## Formato dos dados

Os dados são salvos em linhas de texto com campos separados por ponto e vírgula:

```txt
YYYY-MM-DD HH:MM:SS;T1=0.00V;C1=0.00A;TEMP1=0.00C;MASSA1=0.00kg;T2=0.00V;C2=0.00A;TEMP2=0.00C;MASSA2=0.00kg
```

## Estrutura do repositório

```txt
projeto-embarcados/   Projeto STM32CubeIDE com o firmware em C
Circuitos/            Diagramas, relatórios e materiais de apresentação
README.md             Documentação do projeto
```

## Como abrir o projeto

1. Instale o STM32CubeIDE.
2. Importe a pasta `projeto-embarcados` como projeto existente.
3. Compile o firmware no STM32CubeIDE.
4. Grave o firmware na placa STM32F103C8T6.

## Documentação

Informações completas sobre o circuito estão no arquivo:

```txt
Circuitos/Relatório Data Logger.pdf
```

![Circuito do projeto](Circuitos/circuito_atualizado.png)
