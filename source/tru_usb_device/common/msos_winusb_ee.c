#include "msos_winusb_ee.h"
#include "tru_logger.h"
#include "tru_util.h"
#include "tru_delay.h"

#define REQ_HEADER_LEN 15
#define RES_RD_HEADER_LEN 1
#define RES_WR_HEADER_LEN 1

typedef enum msos_winusb_ee_req_code_e{
	MSOS_WINUSB_REQ_NONE,
	MSOS_WINUSB_REQ_READ,
	MSOS_WINUSB_REQ_WRITE
}msos_winusb_ee_req_code_t;

typedef struct{
	uint8_t code;
	uint8_t dev_addr;
	uint32_t data_addr;
	uint32_t data_len;
	uint8_t data_addr_size;
	uint32_t page_size;
	uint32_t remain;
	uint32_t data_addr_tmp;
}msos_winusb_ee_req_t;

// Weak function prototypes
__attribute__((weak)) void msos_winusb_ee_cb_setup_buffers(void);
__attribute__((weak)) msos_winusb_ee_status_t msos_winusb_ee_is_ready(uint16_t dev_addr, uint32_t trials, uint32_t timeout);
__attribute__((weak)) msos_winusb_ee_status_t msos_winusb_ee_read(void *buf, uint16_t dev_addr, uint16_t addr, uint16_t len, uint8_t addr_size, uint32_t timeout);
__attribute__((weak)) msos_winusb_ee_status_t msos_winusb_ee_write(void *buf, uint16_t dev_addr, uint16_t addr, uint16_t len, uint8_t addr_size, uint32_t timeout);

// Function prototypes
static void cb_reset(tru_usb_msos_t *msos);
static void cb_enumdone(tru_usb_msos_t *msos);
static void cb_rxd_act(tru_usb_msos_t *msos, tru_usb_pc_epo_t *ep, bool is_activated);
static void cb_txd_act(tru_usb_msos_t *msos, tru_usb_pc_epi_t *ep, bool is_activated);
static void cb_rxd_chunk(tru_usb_msos_t *msos, tru_usb_pc_epo_t *ep);
static void cb_rxd_compl(tru_usb_msos_t *msos, tru_usb_pc_epo_t *ep);
static void cb_txd_chunk(tru_usb_msos_t *msos, tru_usb_pc_epi_t *ep);
static void cb_txd_compl(tru_usb_msos_t *msos, tru_usb_pc_epi_t *ep);

static tru_usb_pc_epo_t *rxd_ep;
static tru_usb_pc_epi_t *txd_ep;

static msos_winusb_ee_req_t req;

void msos_winusb_ee_init(
	tru_usb_pc_t *pc,
	tru_usb_msos_t *msos,
	uintptr_t usb_base_addr,
	tru_dwc2_phy_t phy,
	uint8_t speed_sel,
	bool otg_id_pin_supported,
	bool enable_sof_trigger,
	tru_dwc2_dma_mode_t dma_mode
){
	tru_usb_pc_init(
		pc,
		get_msos_winusb_pd_info()->pd,
		usb_base_addr,
		phy,
		speed_sel,
		otg_id_pin_supported,
		enable_sof_trigger,
		dma_mode,
		1
	);
	tru_usb_msos_init(msos, pc, get_msos_winusb_pd_info());

	msos_winusb_ee_cb_setup_buffers();

	rxd_ep = &msos->pc->eps.epos[MSOS_WINUSB_RXD_EPNUM];
	txd_ep = &msos->pc->eps.epis[MSOS_WINUSB_TXD_EPNUM];

	req.code = MSOS_WINUSB_REQ_NONE;

	// Register callback functions
	tru_usb_msos_register_cb_reset(msos, cb_reset);
	tru_usb_msos_register_cb_enumdone(msos, cb_enumdone);
	tru_usb_msos_register_cb_epo_act(msos, MSOS_WINUSB_RXD_EPNUM, cb_rxd_act);
	tru_usb_msos_register_cb_epi_act(msos, MSOS_WINUSB_TXD_EPNUM, cb_txd_act);
	tru_usb_msos_register_cb_epo_chunk(msos, MSOS_WINUSB_RXD_EPNUM, cb_rxd_chunk);
	tru_usb_msos_register_cb_epo_compl(msos, MSOS_WINUSB_RXD_EPNUM, cb_rxd_compl);
	tru_usb_msos_register_cb_epi_chunk(msos, MSOS_WINUSB_TXD_EPNUM, cb_txd_chunk);
	tru_usb_msos_register_cb_epi_compl(msos, MSOS_WINUSB_TXD_EPNUM, cb_txd_compl);
}

void msos_winusb_ee_deinit(tru_usb_msos_t *msos){
	tru_usb_msos_deinit(msos);
	tru_usb_pc_deinit(msos->pc);
}

// =========================================================
// Weak callback functions for application layer to override
// =========================================================

void msos_winusb_ee_cb_setup_buffers(void){

}

msos_winusb_ee_status_t msos_winusb_ee_is_ready(uint16_t dev_addr, uint32_t trials, uint32_t timeout){
	return 0;
}

msos_winusb_ee_status_t msos_winusb_ee_read(void *buf, uint16_t dev_addr, uint16_t addr, uint16_t len, uint8_t addr_size, uint32_t timeout){
	return 0;
}

msos_winusb_ee_status_t msos_winusb_ee_write(void *buf, uint16_t dev_addr, uint16_t addr, uint16_t len, uint8_t addr_size, uint32_t timeout){
	return 0;
}

// ==========
// Call backs
// ==========

void cb_reset(tru_usb_msos_t *msos){
}

void cb_enumdone(tru_usb_msos_t *msos){
}

void cb_rxd_act(tru_usb_msos_t *msos, tru_usb_pc_epo_t *ep, bool is_activated){
	if(is_activated){
		tru_usb_pc_receive(msos->pc, rxd_ep->num, MSOS_WINUSB_RXD_MAX_EXP_LEN, MSOS_WINUSB_RXD_MAX_EXP_LEN);
	}
}

void cb_txd_act(tru_usb_msos_t *msos, tru_usb_pc_epi_t *ep, bool is_activated){
}

void cb_rxd_chunk(tru_usb_msos_t *msos, tru_usb_pc_epo_t *ep){
#if defined(TRU_CFG_USB_LOG_CALLBACK) && TRU_CFG_USB_LOG_CALLBACK == 1
	LOG("CB: EP1 RX CHUNK, XFERRED=%lu\n", ep->lxfer.chunk.total_xferred_size);
#endif
}

void cb_rxd_compl(tru_usb_msos_t *msos, tru_usb_pc_epo_t *ep){
#if defined(TRU_CFG_USB_LOG_CALLBACK) && TRU_CFG_USB_LOG_CALLBACK == 1
	LOG("CB: EP1 RX COMPL, XFERRED=%lu\n", ep->lxfer.whole.total_xferred_size);
#endif

	if(ep->lxfer.whole.total_xferred_size > 0){  // Not a ZLP?
		if(rxd_ep->lxfer.whole.offset == 0){  // Beginning of data?
			// Extract parameters from the received data
			uint8_t *data = rxd_ep->lxfer.chunk.buffers[0].buf;
			req.code = data[0];
			req.dev_addr = data[1];
			req.data_addr = buf_le_to_u32(data + 2);
			req.data_len = buf_le_to_u32(data + 6);
			req.data_addr_size = data[10];
			req.page_size = buf_le_to_u32(data + 11);

			req.remain = req.data_len;
			req.data_addr_tmp = req.data_addr;
		}

		uint32_t total = 0;
		uint8_t *buf;
		uint8_t *buf_hdr = NULL;
		uint32_t bi = 0;  // Buffer index
		uint16_t len;
		msos_winusb_ee_status_t status;

		switch(req.code){
			case MSOS_WINUSB_REQ_READ:
				buf = txd_ep->lxfer.chunk.buffers[bi].buf;
				len = (req.remain > txd_ep->lxfer.chunk.buffers[bi].buf_size) ? txd_ep->lxfer.chunk.buffers[bi].buf_size : req.remain;

				if(rxd_ep->lxfer.whole.offset == 0){  // Beginning of data?
					// Skip header
					if(txd_ep->lxfer.chunk.buffers[bi].buf_size - len < RES_RD_HEADER_LEN){
						len -= RES_RD_HEADER_LEN;
					}
					total += RES_RD_HEADER_LEN;
					buf += RES_RD_HEADER_LEN;
					buf_hdr = txd_ep->lxfer.chunk.buffers[bi].buf;
				}

				while(req.remain && buf){
					if(len > 65535) len = 65535;  // Prevent overflow, in HAL_I2C_Mem_Read() / HAL_I2C_Mem_Write() the len is 16 bits

					status = msos_winusb_ee_read(buf, req.dev_addr, req.data_addr_tmp, len, req.data_addr_size, 1000);  // Read EEPROM
					if(status != EE_OK) break;

					req.remain -= len;
					total += len;
					buf += len;
					req.data_addr_tmp += len;

					// Move to next transmit buffer?
					if(buf >= txd_ep->lxfer.chunk.buffers[bi].buf + txd_ep->lxfer.chunk.buffers[bi].buf_size){
						if(bi < txd_ep->lxfer.chunk.num_registered){
							bi++;
							buf = txd_ep->lxfer.chunk.buffers[bi].buf;
							len = (req.remain > txd_ep->lxfer.chunk.buffers[bi].buf_size) ? txd_ep->lxfer.chunk.buffers[bi].buf_size : req.remain;
						}else{
							buf = NULL;
						}
					}
				}

				if(buf_hdr) buf_hdr[0] = status;

				tru_usb_pc_transmit(msos->pc, txd_ep->num, total, total);

				break;
			case MSOS_WINUSB_REQ_WRITE:
				buf = rxd_ep->lxfer.chunk.buffers[bi].buf;
				len = (req.remain > rxd_ep->lxfer.chunk.buffers[bi].buf_size) ? rxd_ep->lxfer.chunk.buffers[bi].buf_size : req.remain;

				if(rxd_ep->lxfer.whole.offset == 0){  // Beginning of data?
					// Skip header
					buf += REQ_HEADER_LEN;
				}

				while(req.remain && buf){
					if(len > 65535) len = 65535;  // Prevent overflow, in HAL_I2C_Mem_Read() / HAL_I2C_Mem_Write() the len is 16 bits
					if(len > req.page_size) len = req.page_size;  // Restrict to a single page write
					if(len > req.page_size) len = len - len % req.page_size;  // Align ending to 24LC512 EEPROM page size

					printf("%.4x, %.4x\n", (uint16_t)req.data_addr_tmp, len);
					/*
					// Display bytes
					for(int i = 0; i < len; i++){
						printf("%.2x", buf[i]);
					}
					printf("\n");
					*/

					status = msos_winusb_ee_write(buf, req.dev_addr, req.data_addr_tmp, len, req.data_addr_size, 1000);  // Write EEPROM
					tru_delay_ms(64);  // This delay is needed for the eeprom write

					req.remain -= len;
					total += len;
					buf += len;
					req.data_addr_tmp += len;

					// Move to next receive buffer?
					if(buf >= rxd_ep->lxfer.chunk.buffers[bi].buf + rxd_ep->lxfer.chunk.buffers[bi].buf_size){
						if(bi < rxd_ep->lxfer.chunk.num_registered){
							bi++;
							buf = rxd_ep->lxfer.chunk.buffers[bi].buf;
							len = (req.remain > rxd_ep->lxfer.chunk.buffers[bi].buf_size) ? rxd_ep->lxfer.chunk.buffers[bi].buf_size : req.remain;
						}else{
							buf = NULL;
						}
					}
				}

				txd_ep->lxfer.chunk.buffers[0].buf[0] = status;
				tru_usb_pc_transmit(msos->pc, txd_ep->num, RES_WR_HEADER_LEN, RES_WR_HEADER_LEN);

				break;
		}
	}

	tru_usb_pc_receive(msos->pc, rxd_ep->num, MSOS_WINUSB_RXD_MAX_EXP_LEN, MSOS_WINUSB_RXD_MAX_EXP_LEN);
}

void cb_txd_chunk(tru_usb_msos_t *msos, tru_usb_pc_epi_t *ep){
#if defined(TRU_CFG_USB_LOG_CALLBACK) && TRU_CFG_USB_LOG_CALLBACK == 1
	LOG("CB: EP1 TX CHUNK, XFERRED=%lu\n", ep->lxfer.whole.total_xferred_size);
#endif
}

void cb_txd_compl(tru_usb_msos_t *msos, tru_usb_pc_epi_t *ep){
#if defined(TRU_CFG_USB_LOG_CALLBACK) && TRU_CFG_USB_LOG_CALLBACK == 1
	LOG("CB: EP1 TX COMPL, XFERRED=%lu\n", ep->lxfer.whole.total_xferred_size);
#endif
}
