# Estación Terrena NOAA APT — Proyecto de Tesis

Aplicación de escritorio en C/C++ para recibir imágenes satelitales APT de los
satélites NOAA-15/18/19 usando un RTL-SDR v4, con interfaz gráfica (Dear ImGui).
El tracking satelital y la decodificación de imagen están pendientes.

## Estado actual (esqueleto funcional)

- [x] Estructura del proyecto y build system (CMake + FetchContent)
- [x] Ventana GUI (GLFW + Dear ImGui) con paneles: SDR, Frecuencia/Ganancia,
      Tracking (placeholder), Imagen (placeholder)
- [x] Gestor de SDR (`sdr_manager.c/h`) con modo stub, que funciona sin hardware
- [ ] Demodulador FM
- [ ] Decodificador APT
- [ ] Tracking SGP4 + descarga de TLEs
- [ ] Integración real de librtlsdr (activar con `-DENABLE_RTLSDR=ON`)
- [ ] Waterfall / espectro en tiempo real
- [ ] Renderizado de imagen APT en la GUI

## Dependencias (Ubuntu / WSL2)

```bash
sudo apt install -y build-essential cmake git pkg-config \
  libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev \
  libgl-dev libglx-dev libopengl-dev
# Para hardware real:
sudo apt install -y librtlsdr-dev libusb-1.0-0-dev
```

## Compilar

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)
./noaa_station
```

## Referencias
- NOAA KLM User's Guide (formato APT)
- librtlsdr: https://github.com/librtlsdr/librtlsdr
- Celestrak (TLEs): https://celestrak.org/NORAD/elements/
