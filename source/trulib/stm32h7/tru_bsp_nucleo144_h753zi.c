/*
	MIT License

	Copyright (c) 2025 Truong Hy

	Permission is hereby granted, free of charge, to any person obtaining a copy
	of this software and associated documentation files (the "Software"), to deal
	in the Software without restriction, including without limitation the rights
	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
	copies of the Software, and to permit persons to whom the Software is
	furnished to do so, subject to the following conditions:

	The above copyright notice and this permission notice shall be included in all
	copies or substantial portions of the Software.

	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
	SOFTWARE.

	Version: 20260208
*/

#include "tru_bsp_nucleo144_h753zi.h"

#if defined(TRU_CFG_BOARD) && TRU_CFG_BOARD == TRU_OPT_BOARD_NUCLEO144_753ZI

#include "tru_delay.h"
#include "usb/synopsys/tru_dwc2_otg1_isr.h"

#if defined(TRU_CFG_SYSCALL_IO)
	#if TRU_CFG_SYSCALL_IO == TRU_OPT_SYSCALL_IO_SWV
		int _write(int fd, char *ptr, int len) {
			for(int i = 0; i < len; i++){
				ITM_SendChar(*ptr++);  // Retarget to SWV
			}
			return len;
		}
	#endif
#endif

// ====
// Init
// ====

void tru_bsp_init(void){
#if defined(DEBUG)
	// Is icache enabled?
	if(SCB->CCR & SCB_CCR_IC_Msk){
		SCB_DisableICache();
	}

	// Is dcache enabled?
	if(SCB->CCR & SCB_CCR_DC_Msk){
		// Note, seems I found a bug (ST Cube IDE 1.18.1).  Do not call SCB_DisableDCache() when the dcache is already disabled,
		// doing so triggers a hardfault when you access particular memory regions
		SCB_DisableDCache();
	}
#endif

	// Setup generic delay functions to use ST's HAL delay function
	tru_delay_set_corefreq(SystemCoreClock);
	tru_delay_set_tickfreq(TRU_TICKFREQ_1KHZ);
}

// ===
// USB
// ===

// Initialise the USB for device mode
void tru_bsp_usb_init(PCD_HandleTypeDef* hpcd){
	if(hpcd->Instance == USB_OTG_FS){
		// Enable USB OTG FS interrupt
		//HAL_NVIC_SetPriority(OTG_FS_IRQn, 5, 0);  // Same priority as I2S DMA
		//HAL_NVIC_SetPriority(OTG_FS_IRQn, 6, 0);  // Lower priority than I2S DMA (lower number = higher priority)
		HAL_NVIC_SetPriority(OTG_FS_IRQn, 4, 0);  // Higher priority than I2S DMA (lower number = higher priority)
		HAL_NVIC_EnableIRQ(OTG_FS_IRQn);
	}
}

// Override ST's USB OTG FS IRQ handler weak function
void OTG_FS_IRQHandler(void){
	tru_dwc2_otg1_isr();  // Call trulib's USB IRQ handler
}

// Override weak function
unsigned int tru_delay_get_tick(void){
	return HAL_GetTick();
}

// Override weak function
void tru_delay_ms(uintptr_t ms){
	HAL_Delay(ms);
}

#endif
