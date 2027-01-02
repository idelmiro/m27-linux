# Driver de vídeo do N64, Dreamcast e PSP

Mesa 26.2.8 (lima) com o `mesa.patch` desta pasta. Ele alivia o processador a cada desenho e permite levar parte do vídeo para outro núcleo (`mesa_glthread=true`). Não muda a velocidade da GPU. O driver comum do sistema continua valendo para todo o resto; quem escolhe é o `sistema/usr/sbin/m27-retroarch`.

Compilar: Mesa 26.2.8 com o patch aplicado, compilação cruzada para `arm-linux-gnueabihf` (`-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -mthumb`), com `-Dbuildtype=release -Dgallium-drivers=lima -Degl=enabled -Dgbm=enabled -Dgles2=enabled` e LLVM, GLX e Vulkan desligados. Vão para `PROGRAMAS/driver/`, sem símbolos e sem RUNPATH: `libgallium-26.2.8.so`, `libEGL.so.1`, `libGLESv2.so.2`, `libgbm.so.1` e `dri_gbm.so`.

Para voltar ao driver comum num cartão: `export M27_DRIVER=0` em `/jogos/.m27/m27.env` e reiniciar.
