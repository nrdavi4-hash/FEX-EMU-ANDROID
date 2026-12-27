# FEX-EMU-ANDROID

**Versão de desenvolvimento: 2.0.0-alpha**  
Android ARM64 launcher and experimental runtime integration workspace.

> **Status: experimental.** Esta versão organiza a evolução dos subsistemas FEXCore, Orbis e Vulkan/Mali. A numeração 2.0 Alpha não significa que jogos de PS4 já iniciem ou sejam jogáveis.

## Componentes presentes
- Android Java/JNI diagnostics e interface de biblioteca.
- Box64 e FEX em submódulos fixados.
- Wrapper de ciclo de vida FEXCore, condicionado à biblioteca ARM64 e aos headers gerados da mesma revisão.
- Leitor experimental de ELF64 x86-64 sem camada SELF.
- Mapeamento de segmentos ELF com permissões individuais e validação do entry point.
- Registro experimental de NIDs para handlers Orbis.
- Diagnóstico do dispositivo Vulkan Android e pool de buffers Vulkan.

## Bloqueios da 2.0 Alpha
- **FEXCore:** o wrapper de contexto/thread existe, mas o launcher ainda não entrega memória convidada, estado inicial x86-64, syscalls e sinais ao FEXCore. O caminho atual retorna `FEX_NOT_CONNECTED`.
- **SELF/PKG:** não há carregador completo de SELF nem montagem completa PKG/PFS. O leitor ELF aceita apenas ELF64 simples e não protegido.
- **Orbis:** registro de NIDs não equivale a bibliotecas do sistema ou kernel PS4. Linker, syscalls, threads, sincronização e serviços permanecem incompletos.
- **Vulkan/Mali:** a enumeração do Vulkan Android não traduz comandos GCN do PS4. Ainda falta processador de comandos, shader recompiler e camada de recursos/sincronização compatível.

## Plano técnico
Consulte [docs/PS4_PORTING_STATUS.md](docs/PS4_PORTING_STATUS.md), [docs/ANDROID_PS4_PORTING_BLOCKERS.md](docs/ANDROID_PS4_PORTING_BLOCKERS.md), [docs/BACHATA_ARM64_CORE_INTEGRATION.md, [docs/DEVICE_BRIDGE_AND_VALIDATION.md](docs/DEVICE_BRIDGE_AND_VALIDATION.md)](docs/BACHATA_ARM64_CORE_INTEGRATION.md), [docs/FEXCORE_ANDROID_INTEGRATION_STATUS.md](docs/FEXCORE_ANDROID_INTEGRATION_STATUS.md) e [docs/GRAPHICS_MALI.md](docs/GRAPHICS_MALI.md) para estado, bloqueios e critérios de aceitação.

## Build
- Android APK: `.github/workflows/android-build.yml`.
- Box64: `bash scripts/init-submodules.sh`, depois use um ambiente Linux ARM64 e `bash scripts/build-box64.sh`.
- Rootfs: em host Linux ARM64, instale debootstrap e execute `bash scripts/prepare-rootfs.sh`.

## Importante
Uma compilação verde prova apenas que os alvos configurados compilaram. Não prova execução de código x86-64, compatibilidade Orbis, tradução gráfica ou inicialização de Sonic Mania. SELF/PKG protegidos exigem tratamento legítimo de validação; este projeto não implementa quebra ou contorno de criptografia.
