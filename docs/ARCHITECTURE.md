# Arquitetura
O APK Android usa Bionic. Box64 é um runtime Linux e não é uma biblioteca JNI pronta para ligação direta. Execução x86-64 requer ambiente Linux ARM64, bibliotecas convidadas e mecanismo como PRoot/chroot; sandbox e ptrace podem limitar PRoot.
A camada atual é apenas scaffold: interface Android, JNI, inspeção básica de ELF e consulta inicial do loader Vulkan. Não há ainda execução de processos, JIT, syscalls Linux, memória convidada, integração FEXCore ou rootfs.
