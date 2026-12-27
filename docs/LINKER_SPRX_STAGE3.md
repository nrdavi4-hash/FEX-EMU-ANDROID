# Etapa 3 — Linker ELF e preparação de módulos

## O que foi acrescentado

- Inspeção limitada de ELF64 little-endian x86-64 não protegido.
- Leitura de `PT_DYNAMIC`, `DT_NEEDED`, `DT_SONAME`, `DT_STRTAB`, `DT_SYMTAB` e `DT_HASH`.
- Inventário de símbolos globais/fracos definidos e indefinidos quando existe hash SysV.
- Registro explícito e resolução nominal de exports por módulo.
- Limites para tamanhos, contagens, strings e leituras do arquivo.

## Limitações importantes

- Não abre, desembrulha, descriptografa ou valida assinaturas SELF.
- Não implementa o formato privado de metadados SPRX do PS4.
- Não resolve automaticamente imports de módulos comerciais nem cria stubs de bibliotecas Orbis.
- Não aplica relocations PLT/JMP_SLOT ou relocations específicas do PS4.
- Não mapeia páginas executáveis, não chama entry points e não executa código.
- O leitor de símbolos depende de `DT_HASH` SysV; ELF que use somente GNU hash ainda terá dependências/SONAME inspecionados, mas não terá a tabela de símbolos enumerada.
- Os endereços registrados são valores virtuais do convidado, nunca ponteiros de função do processo Android.

## Próximos bloqueios

1. Adicionar testes automatizados com ELF64 homebrew não protegido e fixtures sintéticas.
2. Implementar resolução de relocations suportadas com validação de faixa e permissões.
3. Projetar ABI Orbis/HLE e tabela de syscalls antes de qualquer tentativa de execução.
4. Implementar tradução x86-64 para ARM64 e integração gráfica separadamente.

Esta etapa é infraestrutura de inspeção/linkagem, não um loader PS4 completo e não garante boot de jogos.
