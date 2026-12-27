
# FEXCore - Testes de integração

## Objetivo

Esta pasta contém testes básicos para preparar e validar
a integração do FEXCore ao FEX-EMU-ANDROID.

## Teste atual

### guest_exit.S

Programa Assembly x86-64 que solicita o encerramento
do processo usando a syscall Linux x86-64 número 60.

O código de saída esperado é 0.

### Compilação

Execute na raiz do repositório:

```bash
bash scripts/test-fex-guest.sh
```

O teste verifica:

1. Disponibilidade do assembler.
2. Disponibilidade do linker.
3. Geração do objeto Assembly.
4. Geração do executável ELF x86-64.
5. Arquitetura do executável.

## Resultado esperado

O script deve imprimir:

```text
ELF_TEST_BUILD_OK
```

## Limitações

Este teste NÃO comprova:

- Execução pelo FEXCore.
- Integração com o Android.
- Compatibilidade com jogos Windows.
- Compatibilidade com jogos PS4.
- Execução de arquivos SELF ou PKG.
- Implementação do sistema operacional Orbis.

## Próximos testes

1. Inicialização real do contexto FEXCore.
2. Criação de thread convidada.
3. Integração de memória convidada.
4. Tratamento de syscalls.
5. Execução real do ELF de teste.
6. Verificação do código de saída.
