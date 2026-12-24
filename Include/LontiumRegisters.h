#pragma once

/*
 * Register names, taken verbatim from
 * !docs/LT8619C_Register_List_Preliminary.pdf.
 *
 * The map names bits, not registers. A #define is provided when the map
 * gives the whole 8-bit register a single field name, when the code
 * touches a specific named bit of the register, or (for registers the
 * code writes as a whole byte) the register is named after its first
 * (MSB) field from the map table. The name below is that field name
 * (bit range [x:y] written as _X_Y).
 *
 * The bank select register 0xFF and the bank values 0x60 / 0x80 are not
 * covered by the vendor map; they are named below (user-defined names).
 */

/* Segment/bank select register; not in the vendor map, name user-defined */
#define LT8619C_REG_BANK_SELECT 0xFF

/* Values written to LT8619C_REG_BANK_SELECT; not in the vendor map */
enum bank_t
{
    BANK_DEFAULT = 0x00,
    BANK_RXTX    = 0x60,
    BANK_HDMIRX  = 0x80
};

/* Chip ID returned by CHIP_ID[23:0]; not in the vendor map, name user-defined */
#define LT8619C_ID 0x1604B0

/* Bank 0x60 (control / analog): 16-bit address = 0x6000 + offset */
#define LT8619C_REG_CHIP_ID_23_16                0x00 /* 0x6000 CHIP_ID[23:16] */
#define LT8619C_REG_CHIP_ID_15_8                 0x01 /* 0x6001 CHIP_ID[15:8] */
#define LT8619C_REG_CHIP_ID_7_0                  0x02 /* 0x6002 CHIP_ID[7:0] */
#define LT8619C_REG_RGD_GAT_ANA_REG_SYS_CLK_EN   0x04 /* 0x6004 MSB field RGD_GAT_ANA_REG_SYS_CLK_EN */
#define LT8619C_REG_RGD_GAT_LVDS_CLK_EN          0x06 /* 0x6006 MSB field RGD_GAT_LVDS_CLK_EN */
#define LT8619C_REG_RGD_GAT_CSC_PIX_CLK_EN       0x07 /* 0x6007 MSB field RGD_GAT_CSC_PIX_CLK_EN */
#define LT8619C_REG_RGD_HDMIRX_SW_RST_N          0x09 /* 0x6009 MSB field RGD_HDMIRX_SW_RST_N */
#define LT8619C_REG_RGD_LVDS_SW_RST_N            0x0D /* 0x600D bit 2 RGD_LVDS_SW_RST_N */
#define LT8619C_REG_RG_LVDSPLL_SW_RST_N          0x0E /* 0x600E bit 1 RG_LVDSPLL_SW_RST_N */
#define LT8619C_REG_RGOD_CHK_VID_VS_WID_7_0      0x13 /* 0x6013 RGOD_CHK_VID_VS_WID[7:0] */
#define LT8619C_REG_RGOD_CHK_VID_HS_WID_11_8     0x14 /* 0x6014 RGOD_CHK_VID_HS_WID[11:8] */
#define LT8619C_REG_RGOD_CHK_VID_HS_WID_7_0      0x15 /* 0x6015 RGOD_CHK_VID_HS_WID[7:0] */
#define LT8619C_REG_RGOD_CHK_VID_VS_BP_7_0       0x16 /* 0x6016 RGOD_CHK_VID_VS_BP[7:0] */
#define LT8619C_REG_RGOD_CHK_VID_VS_FP_7_0       0x17 /* 0x6017 RGOD_CHK_VID_VS_FP[7:0] */
#define LT8619C_REG_RGOD_CHK_VID_HS_BP_11_8      0x18 /* 0x6018 RGOD_CHK_VID_HS_BP[11:8] */
#define LT8619C_REG_RGOD_CHK_VID_HS_BP_7_0       0x19 /* 0x6019 RGOD_CHK_VID_HS_BP[7:0] */
#define LT8619C_REG_RGOD_CHK_VID_HS_FP_11_8      0x1A /* 0x601A RGOD_CHK_VID_HS_FP[11:8] */
#define LT8619C_REG_RGOD_CHK_VID_HS_FP_7_0       0x1B /* 0x601B RGOD_CHK_VID_HS_FP[7:0] */
#define LT8619C_REG_RGOD_CHK_VID_VS_TOTAL_11_8   0x1C /* 0x601C RGOD_CHK_VID_VS_TOTAL[11:8] */
#define LT8619C_REG_RGOD_CHK_VID_VS_TOTAL_7_0    0x1D /* 0x601D RGOD_CHK_VID_VS_TOTAL[7:0] */
#define LT8619C_REG_RGOD_CHK_VID_HS_TOTAL_15_8   0x1E /* 0x601E RGOD_CHK_VID_HS_TOTAL[15:8] */
#define LT8619C_REG_RGOD_CHK_VID_HS_TOTAL_7_0    0x1F /* 0x601F RGOD_CHK_VID_HS_TOTAL[7:0] */
#define LT8619C_REG_RGOD_CHK_VID_VS_ACT_11_8     0x20 /* 0x6020 RGOD_CHK_VID_VS_ACT[11:8] */
#define LT8619C_REG_RGOD_CHK_VID_VS_ACT_7_0      0x21 /* 0x6021 RGOD_CHK_VID_VS_ACT[7:0] */
#define LT8619C_REG_RGOD_CHK_VID_HS_ACT_15_8     0x22 /* 0x6022 RGOD_CHK_VID_HS_ACT[15:8] */
#define LT8619C_REG_RGOD_CHK_VID_HS_ACT_7_0      0x23 /* 0x6023 RGOD_CHK_VID_HS_ACT[7:0] */
#define LT8619C_REG_RGD_YCBCR_422TO444_EN        0x52 /* 0x6052 bit 0 RGD_YCBCR_422TO444_EN */
#define LT8619C_REG_RGD_Y2R_EN                   0x53 /* 0x6053 MSB field RGD_Y2R_EN */
#define LT8619C_REG_RGD_LVDS_DP_BIT_SHF          0x59 /* 0x6059 MSB field RGD_LVDS_DP_BIT_SHF */
#define LT8619C_REG_RGD_LVDS_DP_BUS_WID          0x5C /* 0x605C bit 0 RGD_LVDS_DP_BUS_WID */
#define LT8619C_REG_RGD_DT_6B_OUT_EN             0x5F /* 0x605F MSB field RGD_DT_6B_OUT_EN */
#define LT8619C_REG_RG_SYS_CLK_SEL               0x80 /* 0x6080 bit 4 RG_SYS_CLK_SEL */
#define LT8619C_REG_RG_CLK_DET_COMP_EN           0x8B /* 0x608B bit 4 RG_CLK_DET_COMP_EN */
#define LT8619C_REG_RG_LVDSPLL_PD                0xA0 /* 0x60A0 MSB field RG_LVDSPLL_PD */
#define LT8619C_REG_RG_LVDSPLL_LPF_SEL_3_0       0xA1 /* 0x60A1 bits 7:4 RG_LVDSPLL_LPF_SEL[3:0] */
#define LT8619C_REG_RG_LVDSPLL_CPCUR_SET_3_0     0xA2 /* 0x60A2 bits 7:4 RG_LVDSPLL_CPCUR_SET[3:0] */
#define LT8619C_REG_RG_LVDSPLL_PREDIV_SEL_1_0    0xA4 /* 0x60A4 bits 1:0 RG_LVDSPLL_PREDIV_SEL[1:0] */
#define LT8619C_REG_RG_TTL_EN                    0xA8 /* 0x60A8 MSB field RG_TTL_EN */
#define LT8619C_REG_RG_LVDS_C_TX0_ISEL_3_0       0xB0 /* 0x60B0 MSB field RG_LVDS_C_TX0_ISEL[3:0] */
#define LT8619C_REG_RG_LVDS_C_TX2_ISEL_3_0       0xB1 /* 0x60B1 MSB field RG_LVDS_C_TX2_ISEL[3:0] */
#define LT8619C_REG_RG_LVDS_C_TX3_ISEL_3_0       0xB2 /* 0x60B2 MSB field RG_LVDS_C_TX3_ISEL[3:0] */
#define LT8619C_REG_RG_LVDS_D_TX1_ISEL_3_0       0xB3 /* 0x60B3 MSB field RG_LVDS_D_TX1_ISEL[3:0] */
#define LT8619C_REG_RG_LVDS_D_TXC_ISEL_3_0       0xB4 /* 0x60B4 MSB field RG_LVDS_D_TXC_ISEL[3:0] */
#define LT8619C_REG_RG_LVDS_C_TX0_VCOM_SEL_2_0   0xB5 /* 0x60B5 MSB field RG_LVDS_C_TX0_VCOM_SEL[2:0] */
#define LT8619C_REG_RG_LVDS_C_TX1_VCOM_SEL_2_0   0xB6 /* 0x60B6 MSB field RG_LVDS_C_TX1_VCOM_SEL[2:0] */
#define LT8619C_REG_RG_LVDS_C_TX2_VCOM_SEL_2_0   0xB7 /* 0x60B7 MSB field RG_LVDS_C_TX2_VCOM_SEL[2:0] */
#define LT8619C_REG_RG_LVDS_C_TXC_POL_SEL        0xB8 /* 0x60B8 MSB field RG_LVDS_C_TXC_POL_SEL */
#define LT8619C_REG_RG_LVDS_C_TX3_VCOM_SEL_2_0   0xB9 /* 0x60B9 MSB field RG_LVDS_C_TX3_VCOM_SEL[2:0] */
#define LT8619C_REG_RG_LVDS_C_IBIAS_ABS_EN       0xBA /* 0x60BA MSB field RG_LVDS_C_IBIAS_ABS_EN */
#define LT8619C_REG_RG_LVDS_D_TX0_VCOM_SEL_2_0   0xBB /* 0x60BB MSB field RG_LVDS_D_TX0_VCOM_SEL[2:0] */
#define LT8619C_REG_RG_LVDS_D_TX1_VCOM_SEL_2_0   0xBC /* 0x60BC MSB field RG_LVDS_D_TX1_VCOM_SEL[2:0] */
#define LT8619C_REG_RG_LVDS_D_TX2_VCOM_SEL_2_0   0xBD /* 0x60BD MSB field RG_LVDS_D_TX2_VCOM_SEL[2:0] */
#define LT8619C_REG_RG_LVDS_D_TXC_POL_SEL        0xBE /* 0x60BE MSB field RG_LVDS_D_TXC_POL_SEL */
#define LT8619C_REG_RG_LVDS_D_TX3_VCOM_SEL_2_0   0xBF /* 0x60BF MSB field RG_LVDS_D_TX3_VCOM_SEL[2:0] */
#define LT8619C_REG_RG_LVDS_D_IBIAS_ABS_EN       0xC0 /* 0x60C0 MSB field RG_LVDS_D_IBIAS_ABS_EN */

/* Bank 0x80 (HDMI RX): 16-bit address = 0x8000 + offset */
#define LT8619C_REG_RGD_SOFT_RX_HPD              0x06 /* 0x8006 bit 3 RGD_SOFT_RX_HPD */
#define LT8619C_REG_RGOD_HSYNC_DET               0x13 /* 0x8013 bit 0 RGOD_HSYNC_DET */
#define LT8619C_REG_RGD_CLK_STABLE_OPT_1_0       0x2C /* 0x802C bits 5:4 RGD_CLK_STABLE_OPT[1:0] */
#define LT8619C_REG_RGOD_CLK_DET                 0x43 /* 0x8043 bit 7 RGOD_CLK_DET */
#define LT8619C_REG_RGOD_FREQ_CHG                0x44 /* 0x8044 MSB field RGOD_FREQ_CHG */
#define LT8619C_REG_RGOD_FREQ_IN_KHZ_15_8        0x45 /* 0x8045 RGOD_FREQ_IN_KHZ[15:8] */
#define LT8619C_REG_RGOD_FREQ_IN_KHZ_7_0         0x46 /* 0x8046 RGOD_FREQ_IN_KHZ[7:0] */
#define LT8619C_REG_RGOD_PKT_AVI_PB1_7_0         0x71 /* 0x8071 RGOD_PKT_AVI_PB1[7:0] */
#define LT8619C_REG_LVDSPLL_LOCK_OUT             0x87 /* 0x8087 bit 5 LVDSPLL_LOCK_OUT */
#define LT8619C_REG_RGD_EDID_OFST_AUTO_RST_EN    0x8E /* 0x808E MSB field RGD_EDID_OFST_AUTO_RST_EN */
#define LT8619C_REG_RGD_ACCS_EDID_INIT_ADDR_7_0  0x8F /* 0x808F RGD_ACCS_EDID_INIT_ADDR[7:0] */
#define LT8619C_REG_RGOD_EDID_RDATA_7_0          0x90 /* 0x8090 RGOD_EDID_RDATA[7:0] */
