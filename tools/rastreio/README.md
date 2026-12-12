# Rastreio issue <-> codigo

Python 3 stdlib so (o graphify precisa de LLM para docs; aqui o grafo e feito dos fontes C e do git).
Saidas em `graphify-out/` (ignorado pelo git): rode `grafo.py` de novo para regenerar.

- `python3 tools/rastreio/grafo.py` constroi `graphify-out/issues/grafo.json` e `RELATORIO.md` (~1 min; mesmo HEAD, mesma saida).
- `grafo.py depende --arquivo src/x.c | --funcao nome` lista issues.
- `grafo.py sem-codigo` (abertas sem src tocado).
