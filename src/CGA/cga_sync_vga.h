/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2027 Jeremy Simon Thornton
 *
 * chasing the beam on a VGA card running a 200 line CGA mode, where cga_sync_area can't
 * + a VGA draws each line twice, at twice the speed, so counting line ends stops half way. The gap between lines is
 *   about 6 us, too short for an XT to be sure of seeing each one
 * + so this waits by the timer chip, which every PC has: the beam takes the same time to get anywhere every refresh
 * + a VGA refreshes these modes at 70 Hz, and reaches line 0 about 1.2 ms after the start of vertical retrace. A CGA,
 *   at 60 Hz, takes 2.4 ms: what can race the beam to the top of the screen on a CGA may lose on a VGA
 * e.g.
 *  bool is_vga = cga_sync_vga_init();      // once, after setting the mode
 *  ...
 *  if (is_vga) cga_sync_area_vga(top, bottom, cutoff); else cga_sync_area(top, bottom, cutoff);
 */
#ifndef CGA_SYNC_VGA_H
#define CGA_SYNC_VGA_H

#include <stdbool.h>
#include <stdint.h>

/**
 * is this a VGA? if so, time one refresh, ready for cga_sync_area_vga
 * @return true if it is
 * @note call it in the mode to be used. Interrupts are off while it times, up to 29 ms: too short to lose a clock tick,
 *  but a serial mouse may lose a byte or two
 */
bool cga_sync_vga_init();

/**
 * as cga_sync_area, for a VGA: wait so that an update of display lines top .. bottom - 1 isn't caught by the beam
 * race:  top >= cutoff, returns at the start of vertical retrace; the update must finish before the beam gets to top
 * chase: top < cutoff, also waits for the beam to pass line bottom - 1; the update must finish before it is round again
 * lines are the mode's own, 0 to 200, and take 63.5 us each, as on a CGA
 *   race is safe while top >= update lines - 18, chase while bottom <= 206 - update lines
 * @warn call cga_sync_vga_init first, and only use this if it returned true
 */
void cga_sync_area_vga(uint16_t top, uint16_t bottom, uint16_t cutoff);

#endif
