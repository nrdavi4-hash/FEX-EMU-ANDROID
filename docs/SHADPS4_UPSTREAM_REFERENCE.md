# shadPS4 na raiz do projeto

O código-fonte upstream do shadPS4 é disponibilizado no diretório de primeiro nível
`shadPS4/`, como um Git submodule fixado em uma revisão específica.

- Repositório: https://github.com/shadps4-emu/shadPS4
- Caminho neste projeto: `./shadPS4/`
- Commit fixado: `cc8e0583ecf37cfe1f6c48934e055ba8bda1196c`
- Licença upstream: GPL-2.0

## Inicializar o código-fonte

Na raiz deste repositório, execute:

```bash
bash scripts/init-shadps4-reference.sh
```

O script inicializa apenas o submódulo shadPS4, com clone raso, e verifica o commit.
O build Android normal não compila automaticamente o emulador desktop.

## Subsistemas para estudo e portabilidade seletiva

- `shadPS4/src/core/file_format` e `shadPS4/src/core/loader`: formatos de arquivo e carregamento de executáveis PS4.
- `shadPS4/src/core/kernel`: desenho do kernel Orbis/HLE e abstrações de syscall.
- `shadPS4/src/core/libraries` e `shadPS4/src/core/aerolib`: bibliotecas de sistema e resolução de NIDs.
- Threads, TLS e tratamento de sinais: comportamento de processos e execução concorrente.
- `shadPS4/src/shader_recompiler` e `shadPS4/src/video_core`: recompilação de shaders GCN e processamento gráfico.

## Limites técnicos

O shadPS4 upstream é um emulador desktop, não uma biblioteca Android ARM64 pronta.
Suas dependências, pressupostos de execução x86-64, camada de plataforma desktop e
renderer Vulkan/GCN exigem adaptação substancial para Android ARM64 e Mali-G57.

FEXCore traduz instruções x86-64 de espaço de usuário para AArch64; não substitui
o HLE do kernel Orbis, o carregador PS4, nem a tradução da GPU.

O submódulo preserva a origem e a revisão upstream sem copiar indiscriminadamente
arquivos para o projeto. Antes de portar qualquer arquivo, preserve os avisos GPL-2.0
e verifique a compatibilidade das licenças das dependências.

## Estado atual

A presença de `shadPS4/` significa apenas que o código-fonte de referência está
disponível na raiz. Isso não habilita descriptografia PKG/SELF, montagem PFS,
syscalls Orbis, execução de jogos PS4 ou suporte gráfico Mali.
