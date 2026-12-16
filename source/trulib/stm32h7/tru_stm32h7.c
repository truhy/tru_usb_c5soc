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

#include "tru_stm32h7.h"

#if defined(TRU_CFG_CHIPSET) && TRU_CFG_CHIPSET == TRU_OPT_CHIPSET_STM32H7

void tru_sai_update_resfreq(SAI_HandleTypeDef *hsai, uint8_t bit_resolution, uint32_t samp_freq){
	// ===========================
	// Update SAI peripheral clock
	// ===========================

	//HAL_SAI_DeInit(hsai);
	//__HAL_RCC_SAI1_CLK_DISABLE();
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};
	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_SAI1;
	PeriphClkInitStruct.PLL2.PLL2M = 1;

	// Setup PLL values for selected sampling frequency to give correct frequency for sai_x_ker_ck (SAI audio block kernel clock, i.e. SAI controller input clock)
	// with SAI parameters set for:
	// OSR = 0, MCKDIV = 2, FRL = 63
	// OSR = the frequency ratio between sai_x_ker_ck (SAI's own master clock) and frame synchronization (aka sampling frequency) clock to 256x ratio
	// MCKDIV = master clock divider.  An even number is used because the ref manual recommends an even value or big value (higher than 10)
	// FRL = the total frame length (left+right) to 64 bit clocks
	/*
	switch(samp_freq){
		case 44100:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 2*256*44100Hz = 22.5792 MHz
			// PLL divisors below give: 22.57917924 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 49;
			PeriphClkInitStruct.PLL2.PLL2P = 11;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 5523;
			break;
		case 48000:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 2*256*48000Hz = 24.576 MHz
			// PLL divisors below give: 24.57598877 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 49;
			PeriphClkInitStruct.PLL2.PLL2P = 10;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 1245;
			break;
		case 88200:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 2*256*88200Hz = 45.1584 MHz
			// PLL divisors below give: 45.15838623 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 54;
			PeriphClkInitStruct.PLL2.PLL2P = 6;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 1557;
			break;
		case 96000:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 2*256*96000Hz = 49.152 MHz
			// PLL divisors below give: 49.15201823 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 58;
			PeriphClkInitStruct.PLL2.PLL2P = 6;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 8048;
			break;
		case 176400:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 2*256*176400Hz = 90.3168 MHz
			// PLL divisors below give: 90.31677246 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 54;
			PeriphClkInitStruct.PLL2.PLL2P = 3;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 1557;
			break;
		case 192000:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 2*256*192000Hz = 98.304 MHz
			// PLL divisors below give: 98.30383301 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 58;
			PeriphClkInitStruct.PLL2.PLL2P = 3;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 8047;
			break;
		case 352800:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 2*256*352800Hz = 180.6336 MHz
			// PLL divisors below give: 180.6335449 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 72;
			PeriphClkInitStruct.PLL2.PLL2P = 2;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 2076;
			break;
		case 384000:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 2*256*384000Hz = 196.608 MHz
			// PLL divisors below give: 196.6079712 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 78;
			PeriphClkInitStruct.PLL2.PLL2P = 2;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 5269;
			break;
		default:
	}
	*/

	// Setup PLL values for selected sampling frequency to give correct frequency for sai_x_ker_ck (SAI audio block kernel clock, i.e. SAI controller input clock)
	// with SAI parameters set for:
	// OSR = 0, MCKDIV = 1, FRL = 63
	// OSR = the frequency ratio between sai_x_ker_ck (SAI's own master clock) and frame synchronization (aka sampling frequency) clock to 256x ratio
	// MCKDIV = the master clock divider
	// FRL = the total frame length (left+right) to 64 bit clocks
	/*
	switch(samp_freq){
		case 44100:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 1*256*44100Hz = 11.2896 MHz
			// PLL divisors below give: 11.28958962 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 49;
			PeriphClkInitStruct.PLL2.PLL2P = 22;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 5523;
			break;
		case 48000:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 1*256*48000Hz = 12.288 MHz
			// PLL divisors below give: 12.28799438 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 49;
			PeriphClkInitStruct.PLL2.PLL2P = 20;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 1245;
			break;
		case 88200:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 1*256*88200Hz = 22.5792 MHz
			// PLL divisors below give: 22.57919312 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 54;
			PeriphClkInitStruct.PLL2.PLL2P = 12;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 1557;
			break;
		case 96000:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 1*256*96000Hz = 24.576 MHz
			// PLL divisors below give: 24.57600911 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 58;
			PeriphClkInitStruct.PLL2.PLL2P = 12;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 8048;
			break;
		case 176400:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 1*256*176400Hz = 45.1584 MHz
			// PLL divisors below give: 45.15838623 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 54;
			PeriphClkInitStruct.PLL2.PLL2P = 6;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 1557;
			break;
		case 192000:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 1*256*192000Hz = 49.152 MHz
			// PLL divisors below give: 49.1519165 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 58;
			PeriphClkInitStruct.PLL2.PLL2P = 6;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 8047;
			break;
		case 352800:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 1*256*352800Hz = 90.3168 MHz
			// PLL divisors below give: 90.31677246 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 72;
			PeriphClkInitStruct.PLL2.PLL2P = 4;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 2076;
			break;
		case 384000:
			// The ideal input clock to the SAI controller is: MCKDIV*256*fs = 1*256*384000Hz = 98.304 MHz
			// PLL divisors below give: 98.3039856 MHz
			PeriphClkInitStruct.PLL2.PLL2N = 78;
			PeriphClkInitStruct.PLL2.PLL2P = 4;
			PeriphClkInitStruct.PLL2.PLL2FRACN = 5269;
			break;
		default:
	}
	*/

	// Note:
	//   Change SAI input clock frequency
	//   STM32H7 fractional PLL is used here
	//   On the STM32H753ZI the maximum supported RCC SAI clock frequency is 150MHz
	if(samp_freq % 11025 == 0){
		// For all sampling frequencies that are multiple of 11025, e.g. 44100Hz, 88200Hz, 176400Hz, 352800Hz
		// The SAI master input clock is based on our chosen maximum sampling frequency fs and I2S MCLK divider of 1: Mckdiv*256*fs = 1*256*352800Hz = 90.3168 MHz
		// These PLL divisor values produce almost the desired frequency: 90.31677246 MHz
		PeriphClkInitStruct.PLL2.PLL2N = 72;
		PeriphClkInitStruct.PLL2.PLL2P = 4;
		PeriphClkInitStruct.PLL2.PLL2FRACN = 2076;

		// Reduce the SAI master input clock for the desired sampling frequency by applying divider.  Mckdiv is 6 bits so range is 0 to 63
		//hsai->Init.Mckdiv = 352800 / samp_freq;
		hsai->Init.Mckdiv = 90316800 / 256 / samp_freq;
	}else{ //if(samp_freq % 3 == 0)
		// For all sampling frequencies that are multiple of 375, e.g. 48000Hz, 96000Hz, 192000Hz, 384000Hz
		// The SAI master input clock is based on our chosen maximum sampling frequency fs and I2S MCLK divider of 1: Mckdiv*256*fs = 1*256*384000Hz = 98.304 MHz
		// These PLL divisor values produce almost the desired frequency: 98.3039856 MHz
		PeriphClkInitStruct.PLL2.PLL2N = 78;
		PeriphClkInitStruct.PLL2.PLL2P = 4;
		PeriphClkInitStruct.PLL2.PLL2FRACN = 5269;

		// Reduce the SAI master input clock for the desired sampling frequency by applying divider.  Mckdiv is 6 bits so range is 0 to 63
		//hsai->Init.Mckdiv = 384000 / samp_freq;
		hsai->Init.Mckdiv = 98304000 / 256 / samp_freq;
	}

	PeriphClkInitStruct.PLL2.PLL2Q = 2;
	PeriphClkInitStruct.PLL2.PLL2R = 2;
	PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_2;
	PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2VCOWIDE;
	PeriphClkInitStruct.Sai1ClockSelection = RCC_SAI1CLKSOURCE_PLL2;
	HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct);
	//__HAL_RCC_SAI1_CLK_ENABLE();

	// ===================
	// Peripheral DMA init
	// ===================
/*
	hdma->Instance = DMA1_Stream0;
	hdma->Init.Request = DMA_REQUEST_SAI1_A;
	hdma->Init.Direction = DMA_MEMORY_TO_PERIPH;
	hdma->Init.PeriphInc = DMA_PINC_DISABLE;
	hdma->Init.MemInc = DMA_MINC_ENABLE;
	hdma->Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;
	hdma->Init.MemDataAlignment = DMA_MDATAALIGN_WORD;
	hdma->Init.Mode = DMA_CIRCULAR;
	hdma->Init.Priority = DMA_PRIORITY_LOW;
	hdma->Init.FIFOMode = DMA_FIFOMODE_DISABLE;
	hdma->Init.FIFOThreshold = DMA_FIFO_THRESHOLD_HALFFULL;
	hdma->Init.MemBurst = DMA_MBURST_SINGLE;
	hdma->Init.PeriphBurst = DMA_PBURST_SINGLE;
	if(HAL_DMA_Init(hdma) != HAL_OK) Error_Handler();
*/

	// =====================
	// Update SAI controller
	// =====================

	switch(bit_resolution){
		case 16:          hsai->Init.DataSize = SAI_DATASIZE_16; break;
		case 24:          hsai->Init.DataSize = SAI_DATASIZE_24; break;
		case 32: default: hsai->Init.DataSize = SAI_DATASIZE_32;  // All other values default to this
	}
	if(HAL_SAI_Init(hsai) != HAL_OK) Error_Handler();

	// Alternative to above
	//uint32_t datasize
	//switch(bit_resolution){
	//	case 16:          datasize = SAI_PROTOCOL_DATASIZE_16BITEXTENDED; break;
	//	case 24:          datasize = SAI_PROTOCOL_DATASIZE_24BIT; break;
	//	case 32: default: datasize = SAI_PROTOCOL_DATASIZE_32BIT;  // All other values default to this
	//}
	//if(HAL_SAI_InitProtocol(hsai, SAI_I2S_STANDARD, datasize, 2) != HAL_OK) Error_Handler();
}

#endif
