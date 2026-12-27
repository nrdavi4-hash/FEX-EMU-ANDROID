# Vulkan e Mali-G57 MC2

## Estado atual

O APK pode consultar o loader Vulkan Android e enumerar dispositivos físicos visíveis ao driver do sistema. Isso é diagnóstico do host Android, não uma ponte gráfica para aplicações Linux x86-64.

## Por que PRoot não resolve Vulkan sozinho

O rootfs Debian usa glibc; o driver proprietário Mali do Android é construído para a ABI Android/Bionic e depende de componentes do sistema. Copiar bibliotecas do driver para o rootfs ou bind-mount de /vendor não cria compatibilidade ABI e pode causar falhas. Não faça isso.

Uma ponte funcional precisa de uma arquitetura explícita, por exemplo um servidor/cliente de renderização remota compatível com Android, ou uma camada Vulkan translation implementada e testada para Mali. Nenhuma dessas pontes está implementada neste commit.

## Teste obrigatório no aparelho

1. Executar o APK e guardar a saída do diagnóstico Vulkan.
2. Confirmar nome do dispositivo, versão Vulkan, extensões e filas disponíveis.
3. Testar um pequeno programa Vulkan nativo Android.
4. Só então avaliar uma ponte guest-to-host com um programa Linux de teste.
5. Não declarar DXVK/VKD3D funcionais até testar uma aplicação Direct3D real.

Não usar Turnip como substituto para Mali-G57 MC2: Turnip é um driver Mesa para GPUs Qualcomm Adreno.
