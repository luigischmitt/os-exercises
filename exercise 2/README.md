# Exercício: Threads vs Processos

Programa que compara performance entre threads e processos para cálculos estatísticos.

## Como usar:

```bash
make clean
make all
./statistics_complete
```

## O que faz:

- Calcula média, mediana e desvio padrão de 10.000 números
- Compara 4 implementações: 1 thread, 1 processo, 3 threads, 3 processos
- Mede tempos de criação e execução

## Resultados:

O programa mostra uma tabela comparativa dos tempos e speedup.
