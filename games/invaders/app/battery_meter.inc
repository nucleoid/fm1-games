/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* FM-1 stock ADC cut points, approximate charge bars rather than a percentage.
 * https://github.com/AL-255/FM-1-RE/blob/main/docs/io/07-input.md#42-what-fm-1-wires-to-it */
static unsigned battery_filtered, battery_bars = 5, battery_ready, battery_sampled;
static uint32_t battery_sample_time;

static unsigned battery_update(unsigned raw)
{
    static const unsigned cuts[4] = {520,531,550,591};
    uint32_t now = fm1_millis();
    if (battery_sampled && now-battery_sample_time < 250) return 0;
    battery_sampled = 1;
    battery_sample_time = now;
    unsigned before = battery_bars;
    if (raw > 1023) {
        battery_bars = 5;
        battery_ready = 0;
    } else {
        battery_filtered = battery_ready ? (battery_filtered*7+raw+4)/8 : raw;
        battery_ready = 1;
        unsigned next = 0;
        while (next < 4 && battery_filtered >= cuts[next]) ++next;
        /* Two ADC counts of hysteresis around the current charge band. */
        if (battery_bars == 5 ||
            (next > battery_bars && battery_filtered >= cuts[battery_bars]+2) ||
            (next < battery_bars && battery_filtered+2 < cuts[battery_bars-1]))
            battery_bars = next;
    }
    return battery_bars != before;
}
static void battery_draw(uint16_t background)
{
    paint_fill(208,3,30,14,background);
    paint_fill(210,5,24,10,DIM);
    paint_fill(211,6,22,8,background);
    paint_fill(234,8,2,4,DIM);
    if (battery_bars == 5) {
        text(219,7,"?",1,TEXT,background);
        return;
    }
    uint16_t color = battery_bars <= 1 ? 0xf800 : battery_bars == 2 ? AMBER : GREEN;
    for (unsigned bar = 0; bar < battery_bars; ++bar)
        paint_fill(213+5*bar,7,3,6,color);
    if (!battery_bars) paint_fill(213,7,2,6,color);
}
