#include "sdr_manager.h"
#include <string.h>
#include <stdio.h>

#ifdef USE_RTLSDR
#include <rtl-sdr.h>
#endif

static sdr_status_t g_status;
#ifdef USE_RTLSDR
static rtlsdr_dev_t *g_dev = NULL;
#else
static int g_dev_open = 0; /* placeholder cuando no hay libreria real */
#endif

void sdr_manager_init(void)
{
    memset(&g_status, 0, sizeof(g_status));
    g_status.sample_rate_hz = 2048000; /* tasa tipica RTL-SDR */
    g_status.gain_tenths_db = -1;      /* auto por defecto     */
#ifdef USE_RTLSDR
    fprintf(stderr, "[sdr_manager] Compilado con soporte RTL-SDR real.\n");
#else
    fprintf(stderr, "[sdr_manager] Compilado en modo STUB (sin librtlsdr). "
                     "Define ENABLE_RTLSDR=ON en CMake para hardware real.\n");
#endif
}

void sdr_manager_shutdown(void)
{
    sdr_close();
}

int sdr_scan_devices(sdr_device_info_t *out_list, int max_devices)
{
#ifdef USE_RTLSDR
    int count = rtlsdr_get_device_count();
    int n = (count < max_devices) ? count : max_devices;
    for (int i = 0; i < n; i++) {
        out_list[i].index = i;
        out_list[i].available = true;
        const char *name = rtlsdr_get_device_name(i);
        snprintf(out_list[i].name, SDR_NAME_MAXLEN, "%s", name ? name : "RTL-SDR desconocido");
    }
    return n;
#else
    (void)out_list;
    (void)max_devices;
    /* Modo stub: nunca hay dispositivos. La GUI debe mostrar
     * "No se detecto ningun SDR" y ofrecer boton de refrescar. */
    return 0;
#endif
}

bool sdr_open(int device_index)
{
#ifdef USE_RTLSDR
    if (g_dev) sdr_close();
    if (rtlsdr_open(&g_dev, (uint32_t)device_index) != 0) {
        g_dev = NULL;
        return false;
    }
    g_status.connected = true;
    return true;
#else
    (void)device_index;
    return false; /* no hay hardware real en modo stub */
#endif
}

void sdr_close(void)
{
#ifdef USE_RTLSDR
    if (g_dev) {
        rtlsdr_close(g_dev);
        g_dev = NULL;
    }
#endif
    g_status.connected = false;
}

bool sdr_set_frequency(uint32_t freq_hz)
{
    g_status.frequency_hz = freq_hz;
#ifdef USE_RTLSDR
    if (!g_dev) return false;
    return rtlsdr_set_center_freq(g_dev, freq_hz) == 0;
#else
    return g_status.connected; /* en stub, false porque nunca esta conectado */
#endif
}

bool sdr_set_sample_rate(uint32_t rate_hz)
{
    g_status.sample_rate_hz = rate_hz;
#ifdef USE_RTLSDR
    if (!g_dev) return false;
    return rtlsdr_set_sample_rate(g_dev, rate_hz) == 0;
#else
    return g_status.connected;
#endif
}

bool sdr_set_gain(int gain_tenths_db)
{
    g_status.gain_tenths_db = gain_tenths_db;
#ifdef USE_RTLSDR
    if (!g_dev) return false;
    if (gain_tenths_db < 0) {
        return rtlsdr_set_tuner_gain_mode(g_dev, 0) == 0;
    }
    rtlsdr_set_tuner_gain_mode(g_dev, 1);
    return rtlsdr_set_tuner_gain(g_dev, gain_tenths_db) == 0;
#else
    return g_status.connected;
#endif
}

bool sdr_set_bias_tee(bool enable)
{
    g_status.bias_tee_on = enable;
#ifdef USE_RTLSDR
    if (!g_dev) return false;
    return rtlsdr_set_bias_tee(g_dev, enable ? 1 : 0) == 0;
#else
    return g_status.connected;
#endif
}

bool sdr_start_streaming(sdr_iq_callback_t cb, void *ctx)
{
#ifdef USE_RTLSDR
    if (!g_dev) return false;
    /* rtlsdr_read_async es bloqueante: en la version real esto debe correr
     * en un hilo dedicado (ver tracking/threading que agregaremos luego). */
    (void)cb; (void)ctx;
    return true;
#else
    (void)cb; (void)ctx;
    return false;
#endif
}

void sdr_stop_streaming(void)
{
#ifdef USE_RTLSDR
    if (g_dev) rtlsdr_cancel_async(g_dev);
#endif
}

sdr_status_t sdr_get_status(void)
{
    return g_status;
}
