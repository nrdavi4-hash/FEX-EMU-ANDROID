# Vulkan e Mali-G57 MC2

## Estado na 2.0.0-alpha

O APK pode consultar o loader Vulkan Android, enumerar dispositivos físicos e filas. Existe também um pool de buffers Vulkan no código nativo. Esses componentes são infraestrutura do host; **não constituem um renderer PS4**.

## O que ainda falta para PS4

A GPU do PS4 usa a arquitetura AMD GCN. A Mali-G57 é uma GPU ARM. Para executar gráficos de um jogo PS4, não basta abrir uma instância Vulkan. São necessários, no mínimo:

1. Interpretar e validar os comandos gráficos enviados pelo jogo.
2. Implementar o modelo de recursos, heaps, sincronização, filas e estados esperados pelo runtime Orbis.
3. Traduzir shaders GCN para uma representação suportada pelo driver Vulkan Android.
4. Converter formatos, layouts, barreiras, render targets e operações de cópia.
5. Ligar o renderer ao ciclo de vida do processo convidado e coletar logs por comando/shader.
6. Validar em hardware Mali real; não inferir compatibilidade a partir do CI.

## Por que PRoot não resolve Vulkan sozinho

O rootfs Debian usa glibc; o driver proprietário Mali do Android é construído para a ABI Android/Bionic e depende de componentes do sistema. Copiar bibliotecas do driver para o rootfs ou bind-mount de /vendor não cria compatibilidade ABI e pode causar falhas.

Uma ponte funcional precisa de uma arquitetura explícita de tradução guest-to-host, implementada e testada para Mali. Nenhuma tradução de comandos PS4/GCN está implementada nesta versão.

## Teste obrigatório

1. Executar o APK e guardar a saída do diagnóstico Vulkan.
2. Confirmar nome do dispositivo, versão Vulkan, extensões e filas disponíveis.
3. Executar um pequeno programa Vulkan nativo Android e validar criação de dispositivo, swapchain, render pass e apresentação.
4. Criar testes unitários de conversão de formatos, sincronização e recursos antes de conectar o guest.
5. Só então testar uma aplicação convidada através da ponte.
6. Não declarar DXVK/VKD3D funcionais até testar uma aplicação Direct3D real.

Não usar Turnip como substituto para Mali-G57 MC2: Turnip é um driver Mesa para GPUs Qualcomm Adreno.
