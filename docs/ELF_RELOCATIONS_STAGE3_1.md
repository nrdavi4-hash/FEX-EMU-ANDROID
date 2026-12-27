# Etapa 3.1 — Relocations ELF64 x86-64

Esta etapa adiciona um mecanismo isolado para aplicar um subconjunto de relocations
ELF64 do tipo RELA sobre uma imagem guest que já tenha sido mapeada em memória.

## Tipos implementados

- `R_X86_64_RELATIVE`: aplica B + A; exige índice de símbolo zero.
- `R_X86_64_64`: aplica S + A.
- `R_X86_64_GLOB_DAT`: grava S.
- `R_X86_64_JUMP_SLOT`: grava S.

O resolvedor de símbolos é fornecido pelo chamador e deve retornar endereços guest
já relocados. O destino de cada escrita e os cálculos aritméticos são validados.
Todas as relocations são verificadas e calculadas antes de qualquer escrita, evitando
alteração parcial da imagem quando uma entrada é inválida.

## Limites explícitos

- Somente ELF64 x86-64 little-endian em contexto compatível com o chamador.
- Somente entradas `Elf64_Rela`; entradas `REL` não são processadas.
- Não lê tabelas de relocation do arquivo ELF nem conecta automaticamente o
  mecanismo ao loader atual.
- Não implementa PLT lazy binding, TLS, COPY, IFUNC, relocations específicas do
  Orbis, SELF, descriptografia, validação de assinatura ou execução de código.
- Não transforma endereços guest em ponteiros host.
- A integração com o mapeamento real e com a resolução de imports é trabalho posterior.

A compilação Android valida somente a integração de código nativo no APK; não comprova
compatibilidade com jogos PS4 nem execução no Mali-G57.
