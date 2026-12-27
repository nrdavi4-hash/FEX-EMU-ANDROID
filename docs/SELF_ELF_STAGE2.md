# Etapa 2 — SELF e ELF (pré-validação)

## Implementado nesta atualização
- Classificador somente leitura para ELF simples e contêineres com marcadores SCE/SELF conhecidos.
- ELF64 x86-64: validação de classe, endianness, máquina, tabela de program headers e intervalos PT_LOAD.
- Loader C++ existente mantido para imagens ELF simples ET_EXEC/ET_DYN, segmentos PT_LOAD e relocations RELATIVE sem símbolos, em buffer de memória limitado.
- Interface configurada para orientação paisagem.

## Limites
O classificador SELF apenas identifica contêineres prováveis. Não remove proteção, não descriptografa executáveis, não valida assinaturas, não extrai executáveis protegidos e não executa jogos. O loader C++ não está conectado a um executor x86-64 nem ao ambiente Orbis. A identificação por assinatura é heurística e precisa de amostras homebrew/autorizadas para ampliar cobertura.

## Próximos bloqueios técnicos
1. Leitor de metadados SELF documentado e não invasivo.
2. ABI, imports e módulos SPRX com documentação pública/homebrew.
3. Tradutor x86-64→ARM64.
4. Serviços HLE Orbis e sincronização.
5. Backend gráfico compatível e testes no dispositivo.


Status: atualização publicada na main; o APK precisa passar pelo workflow Android para validar a compilação.
