# LONTIUM SEMICONDUCTOR CORPORATION

ClearedEdge™ Technology

## LT8619C

## HDMI To TTL/LVDS Converter

## Register List


<details>
<summary>natural_image</summary>

Abstract geometric pattern with radial lines and a central cross, no text or symbols present
</details>

We produce mixed-signal products for a better digital world!

Revision History

| Version | Owner | Content | Date |
| --- | --- | --- | --- |
| Preliminary | DS.Ren | Initial Release | 08/11/2016 |
|  |  |  |  |

Device Address: 0x64

Offset Address: 0x6000

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CHIP_ID[23:16] |  | RO | 0x16 |

Default: 0x16

Device Address: 0x64

Offset Address: 0x6001

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CHIP_ID[15:8] |  | RO | 0x04 |

Default: 0x04

Device Address: 0x64

Offset Address: 0x6002

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CHIP_ID[7:0] |  | RO | 0xB0 |

Default: 0xB0

Device Address: 0x64

Offset Address: 0x6003

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RESERVED |  | RO | 0xE |
| 3:0 | ECO_VER_DEC[3:0] | Reserved. | RO | 0x0 |

Default: 0xE0

Device Address: 0x64

Offset Address: 0x6004

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGD_GAT_ANA_REG_SYS_CLK_EN | Analog register clock enable(Address range:0x6080-0x60FE). | RW | 0x1 |
| 6 | RGD_GAT_BIM_REG_SYS_CLK_EN | Control register clock enable(Address range:0x6010-0x607F). | RW | 0x1 |
| 5 | RGD_GAT_HDMI_REG_SYS_CLK_EN | HDMI register clock enable(Address range:0x8000-0x809F). | RW | 0x1 |
| 4 | RGD_GAT_HDCP_REG_SYS_CLK_EN | HDCP register clock enable(Address range:0x80A0-0x80CF). | RW | 0x1 |
| 3:2 | RESERVED |  | RW | 0x0 |
| 1 | RGD_GAT_LVDSPLL_LOCK_CLK_EN | LVDS PLL lock detect module clock enable. | RW | 0x0 |
| 0 | RGD_GAT_GPIO_TEST_CLK_EN | GPIO FT test module clock enable. | RW | 0x0 |

Default: 0xF0

Device Address: 0x64

Offset Address: 0x6005

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGD_GAT_HDCP_AUTO_SYS_CLK_EN | HDCP control logic sys_clk clock enable. | RW | 0x1 |
| 6 | RGD_GAT_HDCP_KEY_SYS_CLK_EN | HDCP key management sys_clk clock enable. | RW | 0x1 |
| 5 | RGD_GAT_HDCP_RX_PRTC_CLK_EN | HDCP RX protocol clock enable. | RW | 0x1 |
| 4 | RGD_GAT_RXPLL_LOCK_CLK_EN | RXPLL lock detect module clock enable. | RW | 0x1 |
| 3 | RGD_GAT_CDR_BW_CLK_EN | CDR BW detect module clock enable. | RW | 0x1 |
| 2 | RGD_GAT_HDMIRX_CLK_EN | HDMI RX video related clock enable. | RW | 0x1 |
| 1 | RGD_GAT_PKT_TMDS_CLK_EN | HDMI RX de-packet mode tmds_clk clock enable. | RW | 0x1 |
| 0 | RGD_GAT_HDMIRX_AUD_CLK_EN | HDMI RX audio related clock enable. | RW | 0x1 |

Device Address: 0x64

Offset Address: 0x6006

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGD_GAT_LVDS_CLK_EN | LVDS TX controller module clock enable. | RW | 0x0 |
| 6 | RGD_GAT_BT_CLK_EN | BT TX controller module clock enable. | RW | 0x1 |
| 5 | RGD_GAT_EDID_SYS_CLK_EN | EDID shadow module sys_clk clock enable. | RW | 0x1 |
| 4 | RGD_GAT_ID_SYS_CLK_EN | Dual-mode DP input mode id IIC slave module sys_clk clock enable. | RW | 0x0 |
| 3 | RGD_GAT_CEC_SYS_CLK_EN | CEC controller module sys_clk clock enable. | RW | 0x0 |
| 2 | RGD_GAT_VID_CHK_SYS_CLK_EN | Video check module sys_clk clock enable. | RW | 0x1 |
| 1 | RGD_GAT_VID_CHK_PIX_CLK_EN | Video check module pix_clk clock enable. | RW | 0x1 |
| 0 | RGD_GAT_INT_SYS_CLK_EN | Interrupt process module sys_clk clock enable. | RW | 0x1 |

Default: 0x67

Device Address: 0x64

Offset Address: 0x6007

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGD_GAT_CSC_PIX_CLK_EN | CSC pix_clk clock enable(The bit is set to 1, forbid set to 0). | RW | 0x1 |
| 6 | RGD_GAT_RGB2CBCR_PIX_CLK_EN | RGB to YCbCr 444 converter clock enable. | RW | 0x0 |
| 5 | RGD_GAT_PBPR2CBCR_PIX_CLK_EN | YPbPr to YCbCr converter clock enable. | RW | 0x0 |
| 4 | RGD_GAT_444TO422_PIX_CLK_EN | YCbCr 444 to YCbCr 422 converter clock enable. | RW | 0x0 |
| 3 | RGD_GAT_422TO444_ | YCbCr 422 to YCbCr 444 converter clock enable. | RW | 0x0 |
|  | PIX_CLK_EN |  |  |  |
| 2 | RGD_GAT_CBCR2RGB_PIX_CLK_EN | YCbCr 444 to RGB converter clock enable. | RW | 0x0 |
| 1 | RGD_GAT_RGB_EXPAND_PIX_CLK_EN | RGB range expand process clock enable. | RW | 0x0 |
| 0 | RGD_GAT_PTN_PIX_CLK_EN | FT test pattern process module pix_clk clock enable. | RW | 0x0 |

Device Address: 0x64 Offset Address: 0x6008

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGD_ANA_REG_SW_RST_N | Analog control(Address range:0x6080-0x60FE) register module soft reset. | RW | 0x1 |
| 6 | RGD_BIM_REG_SW_RST_N | Control(Address range:0x6010-0x607F) register module soft reset. | RW | 0x1 |
| 5 | RGD_HDMI_REG_SW_RST_N | HDMI RX control(Address range:0x8000-0x809F) register module soft reset. | RW | 0x1 |
| 4 | RGD_HDCP_REG_SW_RST_N | HDCP control(Address range:0x80A0-0x80CF) register module soft reset. | RW | 0x1 |
| 3:1 | RESERVED |  | RW | 0x7 |
| 0 | RGD_HDMIRX_CDR_LOCK_RST_EN | Use cdr_lock hardware reset HDMI RX logic enable. | RW | 0x0 |

Default: 0xFE

Device Address: 0x64 Offset Address: 0x6009

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGD_HDMIRX_SW_RST_N | HDMI RX control logic soft reset. | RW | 0x1 |
| 6 | RGD_CDR_CTRL0_SW_RST_N | HDMI RX CDR0 control logic soft reset. | RW | 0x1 |
| 5 | RGD_CDR_CTRL1_SW_RST_N | HDMI RX CDR1 control logic soft reset. | RW | 0x1 |
| 4 | RGD_CDR_CTRL2_SW_RST_N | HDMI RX CDR2 control logic soft reset. | RW | 0x1 |
| 3 | RGD_CDR_BW_SW_RST_N | HDMI RX CDR BW detect logic soft reset. | RW | 0x1 |
| 2 | RGD_CDR_INDEX_SW_RST_N | HDMI RX CDR index toggle control logic soft reset. | RW | 0x1 |
| 1 | RGD_RXPLL_LOCK_SW_RST_N | RXPLL lock detect control logic soft reset. | RW | 0x1 |
| 0 | RGD_RXPLL_LOCK_RST_EN | Use RXPLL lock hardware reset PI,CDR and HDMI RX control logic enable. | RW | 0x1 |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x600A

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RW | 0x1 |
| 6 | RGD_LVDSPLL_LOCK_SW_RST_N | LVDSPLL lock detect control logic soft reset. | RW | 0x1 |
| 5 | RGD_HDMI_AUD_SW_RST_N | HDMI RX audio process logic soft reset. | RW | 0x1 |
| 4 | RGD_ACR_LOGIC_SW_RST_N | HDMI RX ACR control logic soft reset. | RW | 0x1 |
| 3 | RGD_ACR_CLK_STABLE_RST_EN | Use clk_stable hardware reset ACR logic enable. | RW | 0x1 |
| 2 | RGD_ACR_AUD_DET_RST_EN | Use audio_detect hardware reset ACR logic enable. | RW | 0x1 |
| 1 | RGD_ACR_MONIT_SW_RST_N | HDMI RX ACR monitor logic soft reset. | RW | 0x1 |
| 0 | RGD_DPLL_LOCK_RST_EN | Use DPLL lock hardware reset audio buffer logic enable. | RW | 0x1 |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x600B

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGD_HDCP_AUTO_SW_RST_N | HDMI RX HDCP auto control logic soft reset. | RW | 0x1 |
| 6 | RGD_HDCP_KEY_SW_RST_N | HDCP key management control logic soft reset. | RW | 0x1 |
| 5 | RGD_HDCP_DDC_SLV_SW_RST_N | HDMI RX HDCP DDC slave control logic soft reset. | RW | 0x1 |
| 4 | RGD_HDCP_RX_PRTC_SW_RST_N | HDCP RX protocol control logic soft reset. | RW | 0x1 |
| 3 | RGD_HDCP_DEC_SW_RST_N | HDCP RX decryption control logic soft reset. | RW | 0x1 |
| 2 | RGD_HDCP_KM_SW_RST_N | HDCP RX Km generation soft reset. | RW | 0x1 |
| 1:0 | RESERVED |  | RW | 0x3 |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x600C

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RW | 0x1 |
| 6 | RGD_EDID_SW_RST_N | EDID shadow module soft reset. | RW | 0x1 |
| 5 | RGD_ID_SW_RST_N | Dual-mode DP input mode id IIC slave module soft reset. | RW | 0x1 |
| 4 | RGD_CEC_SW_RST_N | CEC controller module soft reset. | RW | 0x1 |
| 3 | RGD_MBIST_SW_RST_N | Memory mbist control logic soft reset. | RW | 0x1 |
| 2 | RGD_VID_CHK_SW_RST_N | Video check logic soft reset. | RW | 0x1 |
| 1 | RGD_CSC_SW_RST_N | CSC process logic soft reset. | RW | 0x1 |
| 0 | RGD_INT_SW_RST_N | Interrupt process logic soft reset. | RW | 0x1 |

Device Address: 0x64 Offset Address: 0x600D

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RESERVED |  | RW | 0xF |
| 3 | RGD_PTN_SW_RST_N | FT test pattern process module soft reset. | RW | 0x1 |
| 2 | RGD_LVDS_SW_RST_N | LVDS TX controller module soft reset. | RW | 0x1 |
| 1 | RGD_BT_SW_RST_N | BT TX controller module soft reset. | RW | 0x1 |
| 0 | RGD_BT_AFIFO_SW_RST_N | BT TX afifo soft reset. | RW | 0x1 |

Default: 0xFF

Device Address: 0x64 Offset Address: 0x600E

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RG_RX_CAL_SW_RST_N | HDMI RX calibration soft reset. | RW | 0x1 |
| 6 | RG_RXPLL_SW_RST_N | HDMI RXPLL soft reset. | RW | 0x1 |
| 5 | RG_RXPI0_SW_RST_N | HDMI RX PI0 soft reset. | RW | 0x1 |
| 4 | RG_RXPI1_SW_RST_N | HDMI RX PI1 soft reset. | RW | 0x1 |
| 3 | RG_RXPI2_SW_RST_N | HDMI RX PI2 soft reset. | RW | 0x1 |
| 2 | RG_ACR_SW_RST_N | HDMI RX audio PLL soft reset. | RW | 0x1 |
| 1 | RG_LVDSPLL_SW_RST_N | LVDSPLL soft reset. | RW | 0x1 |
| 0 | RG_CLKGEN_SW_RST_N | LVDS TX clock generation module soft reset. | RW | 0x1 |

Default: 0xFF

Device Address: 0x64 Offset Address: 0x600F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RESERVED |  | RW | 0xFF |

Device Address: 0x64

Offset Address: 0x6010

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_SYNC_VTIME[23:16] | The frame time number for sys_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6011

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_SYNC_VTIME[15:8] | The frame time number for sys_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6012

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_SYNC_VTIME[7:0] | The frame time number for sys_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6013

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_VID_VS_WID[7:0] | The vsync width line number for pix_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6014

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RESERVED |  | RO | 0x0 |
| 3:0 | RGOD_CHK_VID_HS_WID[11:8] | The hsync width number for pix_clk. | RO | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6015

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_VID_HS_WID[7:0] | The hsync width number for pix_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6016

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_VID_VS_BP[7:0] | The vertical back porch line number for pix_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6017

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_VID_VS | The vertical front porch line number for pix_clk. | RO | 0x00 |
|  | _FP[7:0] |  |  |  |

Device Address: 0x64

Offset Address: 0x6018

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RESERVED |  | RO | 0x0 |
| 3:0 | RGOD_CHK_VID_HS_BP[11:8] | The horizontal back porch line number for pix_clk. | RO | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6019

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_VID_HS_BP[7:0] | The horizontal back porch line number for pix_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x601A

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RESERVED |  | RO | 0x0 |
| 3:0 | RGOD_CHK_VID_HS_FP[11:8] | The horizontal front porch line number for pix_clk. | RO | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x601B

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_VID_HS_FP[7:0] | The horizontal front porch line number for pix_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x601C

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RESERVED |  | RO | 0x0 |
| 3:0 | RGOD_CHK_VID_VS_TOTAL[11:8] | The horizontal total pixel number for pix_clk. | RO | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x601D

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_VID_VS_TOTAL[7:0] | The horizontal total pixel number for pix_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x601E

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_VID_HS_TOTAL[15:8] | The vertical total line number for pix_clk. | RO | 0x00 |
| 7:0 | RGOD_CHK_VID_HS_TOTAL[7:0] | The vertical total line number for pix_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x601F

Device Address: 0x64 Offset Address: 0x6020

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RESERVED |  | RO | 0x0 |
| 3:0 | RGOD_CHK_VID_VS_ACT[11:8] | The horizontal active pixel number for pix_clk. | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6021

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_VID_VS_ACT[7:0] | The horizontal active pixel number for pix_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6022

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_VID_HS_ACT[15:8] | The vertical active line number for pix_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6023

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_CHK_VID_HS_ACT[7:0] | The vertical active line number for pix_clk. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6024

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:2 | RESERVED |  | RO | 0x00 |
| 1 | RGOD_CHK_VID_VS_POL | The vsync polarity flag for pix_clk. | RO | 0x0 |
| 0 | RGOD_CHK_VID_HS_POL | The hsync polarity flag for pix_clk. | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x602D

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RESERVED |  | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x602E

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:3 | RESERVED |  | RO | 0x00 |
| 2 | RGD_KEY_MBIST_E | HDCP KEY sram memory bist test enable. | RW | 0x0 |
|  | N |  |  |  |
| 1 | RGD_EDID_MBIST_EN | EDID sram memory bist test enable. | RW | 0x0 |
| 0 | RGD_INT_POL_SEL | Output interrupt polarity select:0 = Output low level active;1 = Output high level active. | RW | 0x0 |

Device Address: 0x64

Offset Address: 0x602F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:1 | RESERVED |  | RO | 0x0 |
| 0 | INT_OUT | Output interrupt status. | RO | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6030

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_MSK0[7:0] | Interrupt 0 mask enable. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x6031

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_MSK1[7:0] | Interrupt 1 mask enable. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x6032

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_MSK2[7:0] | Interrupt 2 mask enable. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x6033

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_MSK3[7:0] | Interrupt 3 mask enable. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x6034

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_MSK4[7:0] | Interrupt 4 mask enable. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x6035

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_MSK5[7:0] | Interrupt 5 mask enable. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x6036

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_MSK6[7:0] | Interrupt 6 mask enable. | RW | 0xFF |
| 7:0 | RGD_INT_MSK7[7:0] | Interrupt 7 mask enable. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x6037

Device Address: 0x64

Offset Address: 0x6038

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_CLR0[7:0] | Interrupt 0 clear. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x6039

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_CLR1[7:0] | Interrupt 1 clear. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x603A

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_CLR2[7:0] | Interrupt 2 clear. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x603B

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_CLR3[7:0] | Interrupt 3 clear. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x603C

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_CLR4[7:0] | Interrupt 4 clear | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x603D

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_CLR5[7:0] | Interrupt 5 clear. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x603E

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_CLR6[7:0] | Interrupt 6 clear. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x603F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_INT_CLR7[7:0] | Interrupt 7 clear. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x6040

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_INT_FLAG0[7:0] | Bit7: RXPLL_LOCK_OUT;Bit6: ~RXPLL_LOCK_OUT;Bit5: HDMI_MODE_DET;Bit4: ~HDMI_MODE_DET; | RO | 0x00 |
|  |  | Bit3: HSYNC_DET;Bit2: ~HSYNC_DET;Bit1: DPLL_LOCK;Bit0: ~DPLL_LOCK. |  |  |

Device Address: 0x64 Offset Address: 0x6041

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_INT_FLAG1[7:0] | Bit7: VIC_CHG;Bit6: AUDIO_DETECT;Bit5: AUD_DATA_ERR;Bit4: ECC_ERR;Bit3: AUD_FULL;Bit2: AUD_EMPTY;Bit1: AUD_ALMOST_FULL;Bit0: AUD_ALMOST_EMPTY. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6042

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_INT_FLAG2[7:0] | Bit7: CDR_LOCK_P;Bit6: ~CDR_LOCK_N;Bit5: DA_RX_CLK_DET;Bit4: ~DA_RX_CLK_DET;Bit3: CLK_STABLE;Bit2: ~CLK_STABLE;Bit1: N_CTS_UNSTB;Bit0: FIFO_ABNM. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6043

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_INT_FLAG3[7:0] | Bit7: AUDIO_MUTE;Bit6: RX_AVMUTE_STATUS;Bit5: RX_R0_PRIM_RDY;Bit4: KM_RDY;Bit3: RX_AKSV_RCVD;Bit2: 1'b0;Bit1: FRM_DEC_EN;Bit0: ~FRM_DEC_EN. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6044

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_INT_FLAG4[7: | Bit7: LVDSPLL_LOCK_OUT; | RO | 0x00 |
|  | 0] | Bit6: ~LVDSPLL_LOCK_OUT;Bit5: LVDS_AFIFO_FULL;Bit4: LVDS_AFIFO_EMPTY;Bit3: 1'b0;Bit2: 1'b0;Bit1: 1'b0;Bit0: CEC_INTERRUPT. |  |  |

Device Address: 0x64

Offset Address: 0x6045

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_INT_FLAG5[7:0] | Reseved. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6046

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_INT_FLAG6[7:0] | Reseved. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6047

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_INT_FLAG7[7:0] | Reseved. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6048

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_GPIO_DI[15:8] | GPI input status:{1'b0 ,ad_cec ,ad_gpio13,ad_gpio15, ad_escl,ad_esda,ad_dscl ,ad_dsda}. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6049

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_GPIO_DI[7:0] | GPI input status:{ad_spdif ,ad_iis_mclk,ad_iis_sclk,ad_iis_ws,ad_iis_d3,ad_iis_sd2 ,ad_iis_d1 ,ad_iis_d0_spdif}. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x604A

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_GPIO_DO[15:8] | GPO output soft set: | RW | 0x00 |
|  |  | {da_gpio15,1'b0,da_gpio13,5'b0_0000}. |  |  |

Device Address: 0x64

Offset Address: 0x604B

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_GPIO_DO[7:0] | GPO output soft set:{da_iis_d0_spdif,da_iis_ws,da_iis_sclk,da_iis_mclk,da_iis_d3 ,da_iis_d2,da_iis_d1 ,da_spdif}. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x604C

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RGD_SPDIF_SEL[1:0] | SD0_SPDIF gpo output select:00 = Output hdmi_sd0;01 = Output GPIO FT test value;10 = Output hdmi_spdif;11 = Output rgd_gpio_do. | RW | 0x0 |
| 5:4 | RGD_IIS_MCLK_SEL[1:0] | IIS_WS gpo output select:00 = Output hdmi_ws;01 = Output GPIO FT test value;10 = Output hdmi_spdif;11 = Output rgd_gpio_do. | RW | 0x0 |
| 3:2 | RGD_IIS_SCLK_SEL[1:0] | IIS_SCLK gpo output select:00 = Output hdmi_sck;01 = Output GPIO FT test value;10 = Output hdmi_spdif;11 = Output rgd_gpio_do. | RW | 0x0 |
| 1:0 | RGD_IIS_WS_SEL[1:0]. | IIS_MCLK gpo output select:00 = Output aud_mclk;01 = Output GPIO FT test value;10 = Output block test bit3;11 = Output rgd_gpio_do. | RW | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x604D

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RGD_IIS_D0_SEL[1:0] | SPDIF gpo output select:00 = Output hdmi_spdif;01 = Output GPIO FT test value;10 = Output hdmi_sd0;11 = Output rgd_gpio_do. | RW | 0x0 |
| 5:4 | RGD_IIS_D1_SEL[1:0] | IIS_SD1 gpo output select:00 = Output hdmi_sd1;01 = Output GPIO FT test value;10 = Output block test bit0;11 = Output rgd_gpio_do. | RW | 0x0 |
| 3:2 | RGD_IIS_D2_SEL[1:0] | IIS_SD2 gpo output select:00 = Output hdmi_sd2;01 = Output GPIO FT test value;10 = Output block test bit1;11 = Output rgd_gpio_do. | RW | 0x0 |
| 1:0 | RGD_IIS_D3_SEL[1:0] | IIS_SD3 gpo output select:00 = Output hdmi_sd3;01 = Output GPIO FT test value;10 = Output block test bit2;11 = Output rgd_gpio_do. | RW | 0x0 |

Device Address: 0x64 Offset Address: 0x604E

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RGD_GPIO13_SEL[1:0] | GPIO13 gpo output select:00 = Output rgd_gpio_do;01 = Output GPIO FT test value;10 = Output bt_tx_field;11 = Output int_out. | RW | 0x0 |
| 5:4 | RGD_GPIO15_SEL[1:0] | GPIO15_gpo output select:00 = Output rgd_gpio_do;01 = Output GPIO FT test value;10 = Output bt_tx_field;11 = Output int_out. | RW | 0x0 |
| 3:2 | RGD_TEST_OUT_SEL[1:0] | Test output block select:00 = HDMI RX test output;01 = Test pattern test output;Others = 4'd0. | RW | 0x0 |
| 1 | RGD_GPI_TEST_EN | GPI FT test enable. | RW | 0x0 |
| 0 | RGD_GPO_TEST_EN | GPO FT test enable. | RW | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x604F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RESERVED |  | RO | 0x0 |
| 5 | RGOD_GPI_TEST_DONE | Production GPI fuction test done status. | RO | 0x0 |
| 4 | RGOD_GPI_TEST_OK | Production GPI fuction test correct status. | RO | 0x0 |
| 3 | RGOD_MONIT_PTN_VT_FLAG | Pattern monit vtotal counter correct flag. | RO | 0x0 |
| 2 | RGOD_MONIT_PTN_HT_FLAG | Pattern monit htotal counter correct flag. | RO | 0x0 |
| 1 | RGOD_MONIT_PTN_DE_FLAG | Pattern monit data enable counter correct flag. | RO | 0x0 |
| 0 | RGOD_MONIT_PTN_DATA_FLAG | Pattern monit video data correct flag. | RO | 0x0 |

Device Address: 0x64 Offset Address: 0x6050

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RESERVED |  | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6051

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:2 | RESERVED |  | RO | 0x00 |
| 1 | RGOD_RANGE_DET_DONE | CSC range detect done. | RO | 0x0 |
| 0 | RGOD_RANGE_DET_FLAG | CSC range detect flag. | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6052

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RESERVED |  | RO | 0x0 |
| 5:4 | RGD_R2Y_MODE[1:0] | CSC RGB to YCbCr convert mode:2'b00 = SDTV;2'b01 = SDPC;2'b10 = HDTV;2'b11 = HDPC. | RW | 0x0 |
| 3 | RGD_R2Y_EN | CSC RGB convert to YCbCr enable. | RW | 0x0 |
| 2 | RGD_YPBPR2YCBCR_EN | CSC YPbPrR convert to YCbCr enable. | RW | 0x0 |
| 1 | RGD_YCBCR_444TO422_EN | CSC YCbCr 444 convert to YCbCr 422 enable. | RW | 0x0 |
| 0 | RGD_YCBCR_422TO444_EN | CSC YCbCr 422 convert to YCbCr 444 enable. | RW | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6053

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6 | RGD_Y2R_EN | CSC YCbCr convert to RGB enable. | RW | 0x0 |
| 5:4 | RGD_Y2R_MODE[1:0] | CSC YCbCr to RGB convert mode:2'b00 = SDTV;2'b01 = SDPC;2'b10 = HDTV;2'b11 = HDPC. | RW | 0x0 |
| 3 | RGD_RGB_EXPAND_EN | RGD_RGB_EXPAND_EN. | RW | 0x0 |
| 2 | RGD_BLANK_CLIP_EN | RGD_BLANK_CLIP_EN. | RW | 0x0 |
| 1 | RGD_BLANK_CLIP_SEL | RGD_BLANK_CLIP_SEL. | RW | 0x0 |
| 0 | RGD_RANGE_DET_EN | RGD_RANGE_DET_EN. | RW | 0x0 |

Device Address: 0x64

Offset Address: 0x6054

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_RANGE_DET_STA_FRM[7:0] | The lines number when range detection start. | RW | 0x02 |

Default: 0x02

Device Address: 0x64

Offset Address: 0x6055

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_RANGE_DET_S TP_FRM[7:0] | The lines number when range detection stop. | RW | 0x03 |

Default: 0x03

Device Address: 0x64

Offset Address: 0x6056

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_RANGE_DET_MIN_SET[7:0] | The minimum RGB/YCbCr value of the given range. | RW | 0x0E |

Default: 0x0E

Device Address: 0x64

Offset Address: 0x6057

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_RANGE_DET_MAX_SET[7:0] | The maximum RGB/YCbCr value of the given range. | RW | 0xF1 |

Default: 0xF1

Device Address: 0x64

Offset Address: 0x6058

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:2 | RESERVED |  | RO | 0x00 |
| 1 | LVDS_AFIFO_EMPTY | LVDS TX controller afifo empty status. | RO | 0x0 |
| 0 | LVDS_AFIFO_FULL | LVDS TX controller afifo full status. | RO | 0x0 |
| 7 | RGD_LVDS_DP_BIT_SHF | Control lvds channel 0-3 output data:0 = Bit(5-0)+bit(7-6);1 = Bit(7-2)+bit(1-0). | RW | 0x0 |
| 6 | RGD_LVDS_DP_EN | Control lvds channel output data:1 = Output normal data;0 = Output 0. | RW | 0x0 |
| 5 | RGD_LVDS_DP_DE | Output de mode data set:1= De mode(hsync and vsync output 0);0 = Sync mode(hsync, vsync and de normally output). | RW | 0x0 |
| 4 | RGD_LVDS_DP_COL_DEP | Display color depth set:1 = 6 bit;0 = 8 bit. | RW | 0x0 |
| 3 | RGD_LVDS_H_POL_ADJ | Output sync mode hsync polarity adjust enable:1 = Enable;0 = Disable. | RW | 0x0 |
| 2 | RGD_LVDS_V_POL_ADJ | Output sync mode vsync polarity adjust enable:1 = Enable;0 = Disable. | RW | 0x0 |
| 1 | RGD_LVDS_DP_PORT_SWAP | Output 2 ports LVDS data swap enable:0 = Disable(1 port output select port-C,2 ports output select port-C+port-D+port-C+port-D+......);1 = Enable(1 port output select port-D,2 ports output select port-D+port-C+port-D+port-C+......). | RW | 0x0 |
| 0 | RGD_LVDS_DP_RGB_BYTE_SWAP | LVDS output RGB data R/B swap:0 = No swap;1 = Swap. | RW | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6059

Device Address: 0x64

Offset Address: 0x605A

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RGD_LVDS_DP_A_RS V_SEL[1:0] | Port A reserve bit output data set:11 = Output 1;Others = Ouput 0. | RW | 0x0 |
| 5:4 | RGD_LVDS_DP_A_D EN_SEL[1:0] | Port A data enable bit output data set:00,01 = Output de;10 = Output 0;11 = Output 1. | RW | 0x0 |
| 3:2 | RGD_LVDS_DP_A_VS _SEL[1:0] | Port A vsync bit output data set:00,01 = Output vsync;10 = Output 0; | RW | 0x0 |
|  |  | 11 = Output 1. |  |  |
| 1:0 | RGD_LVDS_DP_A_HS_SEL[1:0] | Port A hsync bit output data set:00,01 = Output hsync;10 = Output 0;11 = Output 1. | RW | 0x0 |

Device Address: 0x64 Offset Address: 0x605B

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RGD_LVDS_DP_B_RS V_SEL[1:0] | Port B reserve bit output data set:11 = Output 1;Others = Ouput 0. | RW | 0x0 |
| 5:4 | RGD_LVDS_DP_B_DEN_SEL[1:0] | Port B data enable bit output data set:00,01 = Output de;10 = Output 0;11 = Output 1. | RW | 0x0 |
| 3:2 | RGD_LVDS_DP_B_VS _SEL[1:0] | Port B vsync bit output data set:00,01 = Output vsync;10 = Output 0;11 = Output 1. | RW | 0x0 |
| 1:0 | RGD_LVDS_DP_B_HS _SEL[1:0] | Port B hsync bit output data set:00,01 = Output hsync;10 = Output 0;11 = Output 1. | RW | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x605C

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:3 | RESERVED |  | RO | 0x00 |
| 2 | RGD_LVDS_DP_BIT_SWAP | Lvds output 7 bit data mirror:0 = Normal;1 = Bit swap. | RW | 0x0 |
| 1 | RGD_LVDS_DT_ADJ_EN | Blank pixel counter adjust enable:1 = Enable;0 = Disable. | RW | 0x0 |
| 0 | RGD_LVDS_DP_BUS_WID | Display bus width:0 = Single-port output;1 = Dual-port output. |  | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x605F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RESERVED |  | RO | 0x0 |
| 5 | RGD_DT_6B_OUT_E | Display color depth set: | RW | 0x0 |
|  | N | 1 = 6 bit;0 = 8 bit. |  |  |
| 4 | RGD_ROUND6_EN | 8 bit to 6 bit round dither function enable. | RW | 0x0 |
| 3 | RGD_DT6_EN | 8 bit to 6 bit dither function enable. | RW | 0x0 |
| 2 | RGD_DT_FRM_EN | Frame dither mode enable. The bit is active onlyrgd_dt_mode[1:0] is set to 2'b11. | RW | 0x0 |
| 1:0 | RGD_DT_MODE[1:0] | Dither mode select:00 = Error data of first pixel is 2'b00 when rst_n is set 1'b1;01 = Error data of first pixel every frame is 2'b00;10 = Error data of first pixel every line is 2'b00;11 = Error datas of first pixel neighbour lines are different. | RW | 0x0 |

Device Address: 0x64 Offset Address: 0x6060

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RGD_F_GEN_MODE[1:0] | Field signal generate mode select:00 = Field signal edge reference vsync active edge;01 = Field signal edge reference EAV flag;1x = Field signal edge reference hsync active edge. | RW | 0x0 |
| 5 | RGD_HS_POL | Indicate input BT TX module hsync polarity.0 = Active low;1 = Active high. | RW | 0x0 |
| 4 | RGD_VS_POL | Indicate input BT TX module vsync polarity.0 = Active low;1 = Active high. | RW | 0x0 |
| 3 | RGD_IP_SEL | Interlace or progressive indicator:0 = Progressive;1 = Interlace. | RW | 0x0 |
| 2 | RGD_8B_EN | Output 8 bit BT data enable:When rgd_1120_en is set to 0, output BT656 data;When rgd_1120_en is set to 1, output 8 bit BT1120 data. | RW | 0x0 |
| 1 | RGD_16B_EN | Output 16 bit BT data enable.When rgd_1120_en is set to 0, output BTA-T1004 data;When rgd_1120_en is set to 1, output 8 bit BT1120 data. | RW | 0x0 |
| 0 | RGD_1120_EN | Output BT1120 data enable. | RW | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6061

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_DE_DLY[15:8] | The time is from hsync active edge to de posedge. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6062

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_DE_DLY[7:0] | The time is from hsync active edge to de posedge. | RW | 0x80 |

Default: 0x80

Device Address: 0x64 Offset Address: 0x6063

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_HS_ACT[15:8] | The number is active pixel number horizontally. | RW | 0x01 |

Default: 0x01

Device Address: 0x64 Offset Address: 0x6064

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_HS_ACT[7:0] | The number is active pixel number horizontally. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6065

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_HS_TOTAL[15:8] | The number is total pixel number horizontally. | RW | 0x02 |

Default: 0x02

Device Address: 0x64 Offset Address: 0x6066

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_HS_TOTAL[7:0] | The number is total pixel number horizontally. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6067

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_DE_TOP[7:0] | The blank line number is from vsync active edge to de posedge. | RW | 0x10 |

Default: 0x10

Device Address: 0x64 Offset Address: 0x6068

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_VS_2ND_BLK[7 :0] | The blank line number is from the last active line in the first frame to the first active line in the second frame. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6069

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_VS_ACT[15:8] | The number is active line number vertically. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x606A

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_VS_ACT[7:0] | The number is active line number vertically. | RW | 0x40 |

Device Address: 0x64 Offset Address: 0x606B

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_VS_TOTAL[15:8] | The number is total line number vertically. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x606C

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_VS_TOTAL[7:0] | The number is total line number vertically. | RW | 0x60 |

Default: 0x60

Device Address: 0x64 Offset Address: 0x606D

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RGD_TTL_24B_MODE_SEL[2:0] | Control output 24 bit data:000 = Output 3 channel 8 bit data;001 = Output 2 channel 12 bit data;010 = Output 2 channel 10 bit data(high 20 bit active);011 = Output 2 channel 10 bit data(low 20 bit active);100 = Output 3 channel 6 bit data(high 18 bit active);101 = Output 3 channel 6 bit data(low 18 bit active);110 = Output 3 channel 565 bit data(high 16 bit active);111 = Output 3 channel 565 bit data(low 16 bit active). | RW | 0x0 |
| 4 | RGD_TTL_24B_HL_SWAP_EN | 24 bit data high/low bit swap enable. | RW | 0x0 |
| 3 | RGD_TTL_YC_SWAP | When output 2 channel 12 bit data, Y and C swap enable set. | RW | 0x0 |
| 2:0 | RGD_TTL_RGB_SWAP[2:0] | Control RGB swap:000/001/010 = Output data[23:0] is BGR;011 = Output data[23:0] is BRG;100 = Output data[23:0] is GBR;101 = Output data[23:0] is GRB;110 = Output data[23:0] is RBG;111 = Output data[23:0] is RGB. | RW | 0x0 |
| 7:5 | RGD_TTL_8B_HL_SWAP_EN[2:0] | Control RGB 8 bit high/low bit swap:[0] = Control output 8 bit red data high/low bit swap;[1] = Control output 8 bit green data high/low bit swap;[2] = Control output 8 bit blue data high/low bit swap. | RW | 0x0 |
| 4:3 | RGD_TTL_12B_HL_SWAP_EN[1:0] | Control 12 bit data high/low bit swap enable:[0] = Control output low 12 bit high/low bit swap;[1] = Control output high 12 bit high/low bit swap. | RW | 0x0 |
| 2:0 | RGD_TTL_BT_MODE_SEL[2:0] | Control output active BT data:0xx = Output 24 bit active data;100 = Output 20 bit active data(high 20 bit active);101 = Output 20 bit active data(low 20 bit active);110 = Output 16 bit acitve data(high 16 bit active);111 = Output 16 bit active data(low 16 bit active). | RW | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x606E

Device Address: 0x64 Offset Address: 0x606F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:3 | RESERVED |  | RO | 0x00 |
| 2 | RGD_EAV_CHG_EN | Vblank signal change position select:0 = Vblank change reference hsync active edge;1 = Vblank change reference EAV flag. | RW | 0x0 |
| 1 | RGD_LINE_NUM_EN | Insert line number data in BT data sream. | RW | 0x0 |
| 0 | RGD_TTL_INV_EN | Inverse every data bit enable. | RW | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6070

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_1ST_VCNT[15:8] | When rgd_f_gen_mode!=2'b00, the register is used, it decide the first frame field change position. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6071

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_1ST_VCNT[7:0] | When rgd_f_gen_mode!=2'b00, the register is used, it decide the first frame field change position. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x6072

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_2ND_VCNT[15:8] | When rgd_f_gen_mode!=2'b00, the register is used, it decide the second frame field change position. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6073

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_2ND_VCNT[7:0] | When rgd_f_gen_mode!=2'b00, the register is used, it decide the second frame field change position. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6074

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RESERVED |  | RO | 0x0 |
| 3 | RGD_RX_PTN_EN | TX source video select:0 = Select HDMI RX video;1 = Select internal pattern. | RW | 0x0 |
| 2:0 | RGD_PTN_SEQ_SEL[2:0] | Define sequential same value pixel/line number:000 = 1;001 = 2;010 = 4;011 = 8;100 = 16;101 = 32;110 = 64;111 = 128. | RW | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6075

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGD_PTN_INTERLACE_EN | Interlace or progressive indicator:0 = Progressive;1 = Interlace. | RW | 0x0 |
| 6 | RGD_PTN_DATA_INV | Video pattern data invert enable:1 = Invert;0 = Normal. | RW | 0x0 |
| 5:3 | RGD_PTN_MODE_SEL[2:0] | Defines pattern image mode:0 = Data from register“RGD_PTN_DATA_VALUE”;1 = Display black and white crossing;2 = Display white crossing in black background;3 = Display black belt and white belt crossing(vertically);4 = Display black belt and white belt crossing(horizontally);5 = Display black wire in white background;6 = Display mutative belt step by step(vertically); | RW | 0x7 |
|  |  | 7 = Display mutative belt step by step(horizontally). |  |  |
| 2:0 | RGD_PTN_CHNL_SEL[2:0] | Defines pattern data mode:000 = (R,G,B) 00, 00, 00;001 = (R,G,B) 00, 00, DP_DATA;010 = (R,G,B) 00, DP_DATA, 00;011 = (R,G,B) 00, DP_DATA, DP_DATA;100 = (R,G,B) DP_DATA, 00, 00;101 = (R,G,B) DP_DATA, 00, DP_DATA;110 = (R,G,B) DP_DATA, DP_DATA, 00;111 = (R,G,B) DP_DATA, DP_DATA, DP_DATA. | RW | 0x7 |

Device Address: 0x64

Offset Address: 0x6076

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_PTN_DATA_VALUE[7:0] | Pattern data value setting. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6077

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_HS_WIDTH[15:8] | H sync width pixel number setting for test pattern generation. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6078

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_HS_WIDTH[7:0] | H sync width pixel number setting for test pattern generation. | RW | 0x40 |

Default: 0x40

Device Address: 0x64

Offset Address: 0x6079

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_VS_WIDTH[7:0] | V sync width line number setting for test pattern generation. | RW | 0x04 |

Default: 0x04

Device Address: 0x64

Offset Address: 0x607A

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RGD_PTN_VCNT_THR[3:0] | Pattern monit vtotal counter error threshold. | RW | 0x0 |
| 3:0 | RGD_PTN_HCNT_THR[3:0] | Pattern monit htotal counter error threshold. | RW | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x607B

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RESERVED |  | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6080

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4 | RG_SYS_CLK_SEL | System clk select:0 = From xtal clk;1 = From ring. | RW | 0x1 |
| 3:0 | RG_RING_IBIAS_SEL[3:0] | Ring current setting:4b'0000 = 0uA;4b'0001 = 12.5uA;4b'0010 = 25uA;4b'0011 = 37.5uA;4b'0100 = 50uA;4b'0101 = 62.5uA;4b'0110 = 75uA;4b'0111 = 87.5uA;4b'1000 = 100uA;4b'1001 = 112.5uA;4b'1010 = 125uA;4b'1011 = 137.5uA;4b'1100 = 150uA;4b'1101 = 162.5uA;4b'1110 = 175uA;4b'1111 = 187.5uA. | RW | 0x8 |

Default: 0x18

Device Address: 0x64

Offset Address: 0x6081

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_GPIO13_SET[3:0] | GPIO13 driver current setting:2b'0000 = Disable IO output;2b'0001 = IO output drive strength 5mA;2b'0011 = IO output drive strength 15mA;2b'0111 = IO output drive strength 25mA;2b'1111 = IO output drive strength 35mA. | RW | 0x0 |
| 3:0 | RG_GPIO15_SET[3:0] | GPIO15 driver current setting:2b'0000 = Disable IO output;2b'0001 = IO output drive strength 5mA;2b'0011 = IO output drive strength 15mA;2b'0111 = IO output drive strength 25mA;2b'1111 = IO output drive strength 35mA. | RW | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6082

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_SPDIF_SET[3:0] | SPDIF driver current setting:2b'0000 = Disable IO output;2b'0001 = IO output drive strength 5mA;2b'0011 = IO output drive strength 15mA;2b'0111 = IO output drive strength 25mA;2b'1111 = IO output drive strength 35mA. | RW | 0x3 |
| 3:0 | RG_IIS_D1_SET[3:0] | IIS_D1 driver current setting:2b'0000 = Disable IO output;2b'0001 = IO output drive strength 5mA;2b'0011 = IO output drive strength 15mA;2b'0111 = IO output drive strength 25mA;2b'1111 = IO output drive strength 35mA. | RW | 0x3 |

Default: 0x33

Device Address: 0x64 Offset Address: 0x6083

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_IIS_D2_SET[3:0] | IIS_D2 driver current setting:2b'0000 = Disable IO output;2b'0001 = IO output drive strength 5mA;2b'0011 = IO output drive strength 15mA;2b'0111 = IO output drive strength 25mA;2b'1111 = IO output drive strength 35mA.2b'1111 = IO output drive strength 35mA. | RW | 0x3 |
| 3:0 | RG_IIS_D3_SET[3:0] | IIS_D3 driver current setting:2b'0000 = Disable IO output;2b'0001 = IO output drive strength 5mA;2b'0011 = IO output drive strength 15mA;2b'0111 = IO output drive strength 25mA;2b'1111 = IO output drive strength 35mA. | RW | 0x3 |

Default: 0x33

Device Address: 0x64 Offset Address: 0x6084

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_IIS_D0_SPDIF_SET[3:0] | IIS_D0_SPDIF driver current setting:2b'0000 = Disable IO output;2b'0001 = IO output drive strength 5mA;2b'0011 = IO output drive strength 15mA;2b'0111 = IO output drive strength 25mA;2b'1111 = IO output drive strength 35mA. | RW | 0x3 |
| 3:0 | RG_IIS_WS_SET[3:0] | IIS_WS driver current setting:2b'0000 = Disable IO output;2b'0001 = IO output drive strength 5mA; | RW | 0x3 |
|  |  | 2b'0011 = IO output drive strength 15mA;2b'0111 = IO output drive strength 25mA;2b'1111 = IO output drive strength 35mA. |  |  |

Device Address: 0x64 Offset Address: 0x6085

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_IIS_MCLK_SET[3:0] | IIS_MCLK driver current setting:2b'0000 = Disable IO output;2b'0001 = IO output drive strength 5mA;2b'0011 = IO output drive strength 15mA;2b'0111 = IO output drive strength 25mA;2b'1111 = IO output drive strength 35mA. | RW | 0x3 |
| 3:0 | RG_IIS_SCLK_SET[3:0] | IIS_SCLK driver current setting:2b'0000 = Disable IO output;2b'0001 = IO output drive strength 5mA;2b'0011 = IO output drive strength 15mA;2b'0111 = IO output drive strength 25mA;2b'1111 = IO output drive strength 35mA. | RW | 0x3 |

Default: 0x33

Device Address: 0x64 Offset Address: 0x6088

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:3 | RG_BG33_RES_SET[4 :0] | Bandgap inner resistor for abs bias gen adjustment | RW | 0x13 |
| 2 | RG_BG33_ABS_BIAS_PD | 3.3v bandgap absolute bias generation power down: 0 = Normal work; 1 = Power down. | RW | 0x0 |
| 1 | RG_BG33_RELA_BIAS_PD | 3.3v bandgap relative bias generation power down: 0 = Normal work; 1 = Power down. | RW | 0x0 |
| 0 | RG_BG33_CORE_PD | 3.3v bandgap power down: 0 = Normal work; 1 = Power down. | RW | 0x0 |

Default: 0x98

Device Address: 0x64 Offset Address: 0x6089

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_BG33_RING_FRE Q_SEL[3:0] | 3.3v bandgap chop clk frequency setting: 4'b0000 = 3.5M; 4'b0100 = 5M; 4'b1111 = 6.5M. | RW | 0x8 |
| 3 | RG_BG33_INR_EN | Internal/external resistance select for abs bias gen: 0 = Select external resistance; | RW | 0x1 |
|  |  | 1 = Select internal resistance. |  |  |
| 2 | RG_BG33_RING_TEST_EN | 3.3v bandgap chop clk test enbale:0 = Disable;1 = Enable. | RW | 0x0 |
| 1 | RG_BG33_RING_EN | 3.3v bandgap chop clk enable:0 = Disable;1 = Enable. | RW | 0x0 |
| 0 | RG_BG33_CHOP_EN | 3.3v bandgap chop function enable:0 = Disable;1 = Enable. | RW | 0x0 |

Device Address: 0x64

Offset Address: 0x608A

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RG_RX_CAL_CNT_SET[1:0] | Calibration counter setting:2b'00 = Calibrating 15 times;2b'01 = Calibrating 31 times;2b'10 = Calibrating 47 times;2b'11 = Calibrating 63 times. | RW | 0x3 |
| 5 | RG_RX_CAL_AUTO_PD_EN | 1 = Enable auto power-down after calibration done:0 = Disable auto power-down after calibration done. | RW | 0x1 |
| 4 | RG_RX_CAL_EN | 1 = Calibration enabled;0 = Calibration disabled. | RW | 0x1 |
| 3:0 | RG_AFE_BW_SET[3:0] | AFE bandwidth setting:4'b0001 = Low bandwidth,high gain;4'b111 = Hight bandwidth,low gain. | RW | 0x8 |

Default: 0xF8

Device Address: 0x64

Offset Address: 0x608B

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x4 |
| 4 | RG_CLK_DET_COMP_EN | 0 = Power down;1 = DC mode clk detector comparator is enable. | RW | 0x1 |
| 3 | RG_RX_20K_N_DOWN_EN | 0 = Normal;1 = 20k pull down enable. | RW | 0x0 |
| 2 | RG_RX_20K_P_DOWN_EN | 0 = Normal;1 = 20k pull down enable. | RW | 0x0 |
| 1 | RG_CLK_DET_SEL |  | RW | 0x1 |
| 0 | RG_RX_PD | 1 = Power down receiver rx phy;0 = Normal operation. | RW | 0x0 |

Default: 0x92

Device Address: 0x64

Offset Address: 0x608C

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RG_RX_DC_BIAS_SET[7:0] |  | RW | 0x25 |

Device Address: 0x64

Offset Address: 0x608D

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RG_RX_DC_BIAS_SET_CLK[7:0] |  | RW | 0x25 |

Default: 0x25

Device Address: 0x64

Offset Address: 0x608E

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RG_RX_TERM_SET[7 :0] | Soft ware set of RX term | RW | 0x5D |

Default: 0x5D

Device Address: 0x64

Offset Address: 0x608F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RG_ANA_RX_RSV0[7 :0] |  | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6090

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RG_ANA_RX_RSV1[7 :0] |  | RW | 0xFF |

Default: 0xFF

Device Address: 0x64

Offset Address: 0x6091

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:3 | RESERVED |  | RO | 0x00 |
| 2 | RGO_BTCLK_DLY_DET | Internal dealy calibration circuit output status:(By this status to find the best BT clock)0 = BT clock is ahead;1 = BT clock is lag. | RO | 0x0 |
| 1 | RGO_INTER_RESCAL_DET | Internal resistor calibration circuit output status:(By this status to find the internal resistor) | RO | 0x0 |
| 0 | RGO_RX_CAL_DONE |  | RO | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6092

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGO_RX_TERM_SET_CAL[7:0] | RX term calibration value output. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x6093

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RG_INTER_RESCAL_PD | Internal resistor calibration circuit power down:0 = Normal work;1 = Power down. | RW | 0x1 |
| 6:0 | RESERVED |  | RO | 0x00 |

Device Address: 0x64 Offset Address: 0x6094

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RG_RXPLL_PD | Rx pll power down:0 = Normal work;1 = Power down. | RW | 0x0 |
| 6 | RG_RXPLL_REF_SEL | Rx pll reference select:0 = TMDS clock as reference;1 = System clock as reference. | RW | 0x0 |
| 5 | RG_RXPLL_CP_SEL |  | RW | 0x1 |
| 4 | RG_RXPLL_VCO_SEL |  | RW | 0x1 |
| 3 | RG_RXPI_PD | PI power down:0 = Normal work;1 = Power down. | RW | 0x0 |
| 2:0 | RG_RXPI_CH_PD[2:0] | Three channel PI power down:0 = Normal work;1 = Power down. | RW | 0x0 |

Default: 0x30

Device Address: 0x64 Offset Address: 0x6096

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RG_RXPLL_BTCLK_EN | 0 = The doub clock is invalid;1 = The doub clock is valid. | RW | 0x0 |
| 6:5 | RG_RXPLL_BTCLK_MUXSEL[1:0] | These bits select the reference clock for lvdspll:2'b00 = NC;2'b01 = Doub clock;2'b10 = Drpt clock;2'b11 = Pixel clock. | RW | 0x2 |
| 4 | RG_RXPLL_LPF_SEL |  | RW | 0x1 |
| 3:0 | RG_RXPLL_LPF_SET[3:0] |  | RW | 0x1 |

Default: 0x51

Device Address: 0x64 Offset Address: 0x6097

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RG_RXPLL_DRPT_DIVSEL[1:0] | Refer rg_rxpll_pixck_en:2'b00 = /1;2'b01 = /2; | RW | 0x0 |
|  |  | 2'b10 = /4;2'b11 = /8. |  |  |
| 5:4 | RESERVED |  | RO | 0x0 |
| 3 | RG_RXPLL_CPCUR_SEL | Adaptive PLL mode:0 = Low BW;1 = High BW. | RW | 0x1 |
| 2 | RG_RXPLL_LOCKEN | 0 = RX PLL lock signal is invalid;1 = RX PLL lock signal is valid. | RW | 0x1 |
| 1:0 | RG_RXPLL_BUFISEL[1:0] |  | RW | 0x2 |

Device Address: 0x64

Offset Address: 0x6098

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RG_RXPLL_PIXCK_EN | 0 = Pixel clock is invalid;1 = Pixel clock is valid. | RW | 0x1 |
| 6 | RG_RXPLL_TMDSCK_DETECT_EN | Auto reset PLL by clock detect signal when this bit is set to 1. | RW | 0x1 |
| 5:4 | RG_RXPI_CURSEL[1:0] |  | RW | 0x2 |
| 3 | RESERVED |  | RO | 0x0 |
| 2:0 | RG_RXPI_PHASE_ADJ[2:0] | 3'b100 = Normal mode,3'b010 = PI phase compensating. | RW | 0x4 |

Default: 0xE4

Device Address: 0x64

Offset Address: 0x609F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6 | RG_ACR_VCODIV_SEL | ACR analog vco div selection signal:0 = Div3;1 = Div1/2/4/8. | RW | 0x0 |
| 5 | RG_ACR_REFCLK_SEL | ACR analog ref clk selection signal:0 = Xtal_clk as refclk;1 = Tmds_clk as refclk. | RW | 0x0 |
| 4 | RG_ACR_PD | ACR analog power down:0 = Normal work;1 = Power down. | RW | 0x0 |
| 3 | RG_ACR_MCLK_INV_CTRL | Inverting test clcok output control:0 = Non-inverted output;1 = Inverted output. | RW | 0x0 |
| 2:0 | RG_ACR_MCLK_FREQ_SEL[2:0] | Mclk output frequency selection:3'b000 = Clk_ref test; 3'b001 = Clk_fb test;3'b010 = 64fs; 3'b011 = 128fs; 3'b100 = 768fs; | RW | 0x7 |
|  |  | 3'b101 = 512fs; 3'b110 = 384fs; 3'b111 = 256fs. |  |  |

Device Address: 0x64

Offset Address: 0x60A0

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RG_LVDSPLL_PD | LVDS pll power down:0 = Normal work;1 = Power down. | RW | 0x1 |
| 6 | RG_LVDSPLL_CP_SEL | 1 = Adaptive BW tracking PLL;0 = Second order passive LPF PLL. | RW | 0x1 |
| 5 | RG_LVDSPLL_CPCUR_SEL | Set the charge bump of Adaptive PLL:1 = High BW;0 = Low BW. | RW | 0x0 |
| 4 | RG_LVDSPLL_LOCK_EN | This bit controls the operation of PLL locking block. | RW | 0x1 |
| 3 | RG_LVDSPLL_REF_SEL | LVDS pll reference select:0 = Doub clock as reference;1 = Pixel clock as reference. | RW | 0x1 |
| 2 | RG_LVDSPLL_DUAL_MODE_EN | LVDS pix clock select:1 = 2x lvds clock as pix clock;0 = 1x lvds clock as pix clock. | RW | 0x0 |
| 1 | RG_LVDSPLL_HALF_MODE_EN | LVDS pix clock select:1 = 4x lvds clock as pix clock;0 = 2x lvds clock as pix clock. | RW | 0x0 |
| 0 | RG_LVDSPLL_DOUB_MODE_EN | BT clock clock select:1 = 2x ref clock as BT clock;0 = 1x ref clock as BT clock. | RW | 0x0 |

Default: 0xD8

Device Address: 0x64

Offset Address: 0x60A1

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_LVDSPLL_LPF_SEL[3:0] |  | RW | 0x4 |
| 3:0 | RG_LVDSPLL_LPFRES_SET[3:0] | When rg_lvdspll_lpfres_set[0] = ‘0’, rg_lvdspll_lpfres_set[3:1] is invalid. When rg_lvdspll_lpfres_set[0] = ‘1’, rg_lvdspll_lpfres_set[3:1]: 3'b001 = 50uA—250uA; 3'b010 = 50uA—200uA; 3'b100 = 50uA—150uA. | RW | 0x0 |

Default: 0x40

Device Address: 0x64

Offset Address: 0x60A2

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_LVDSPLL_CPCUR_SET[3:0] |  |  | 0x2 |
| 3:0 | RG_LVDSPLL_BTCLK_PHSEL[3:0] | Rg_lvdspll_btclk_phsel&lt;3>:polarity select.Rg_lvdspll_btclk_phsel&lt;2:0>:3'b000 = Use the pahse 0;3'b001 = Use the pahse 1;3'b010 = Use the pahse 2;3'b011 = Use the pahse 3;3'b100 = Use the pahse 4. | RW | 0x0 |

Device Address: 0x64 Offset Address: 0x60A3

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6 | RG_LVDSPLL_BTCLK_PHEN | When this bit set to 1,the output BT clock will be programmed by rg_lvdspll_btclk_phsel&lt;3:0>. | RW | 0x0 |
| 5:4 | RG_LVDSPLL_TEST_SEL[1:0] | 2'b00 = Power as test signal;2'b01 = Reference clock as test signal;2'b10 = Feed back clock as test signal;2'b11 = Reset singal as test signal. | RW | 0x0 |
| 3:2 | RG_LVDSPLL_BTCLK_MUXSEL[1:0] | BT doub clock source select:2'b00 = From reference clock;2'b01 = From clock divider by 5(PLL);2'b10 = From clock divider by 7(PLL);2'b11 = From clock divider by 3.5(PLL). | RW | 0x0 |
| 1:0 | RG_LVDSPLL_BTCLK_DIVSEL[1:0] | BT doub clock divider select:2'b00 = /1;2'b01 = /2;2'b10 = /4;2'b11 = /8. | RW | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x60A4

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RESERVED |  | RO | 0x0 |
| 5 | RG_BTCLK_DFT_EN | This bit controls the IO of output BT clock for DFT:1 = DFT mode;0 = Normal mode. | RW | 0x0 |
| 4 | RG_BTCLK_DLY_DET_EN | This bit controls the block of delay-detect about BT clock:1 = "Rgo_btclk_dly_det" is valid;0 = "Rgo_btclk_dly_det" is invalid. | RW | 0x0 |
| 3 | RG_LVDSPLL_CLK_P | This bit controls the polarity of the output BT clock. | RW | 0x0 |
|  | OLSEL |  |  |  |
| 2 | RG_LVDSPLL_DDRMOD_EN | When this bit set to 1,the output BT clock will be divided by 2. | RW | 0x0 |
| 1:0 | RG_LVDSPLL_PREDIV_SEL[1:0] | Reference clock divider select:2'b00 = /1;2'b01 = /2;2'b10 = /4;2'b11 = /8. | RW | 0x0 |

Device Address: 0x64 Offset Address: 0x60A7

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RESERVED |  | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x60A8

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RESERVED |  | RO | 0x0 |
| 3 | RG_TTL_EN | TTL phy enable control:0 = Disable;1 = Enable. | RW | 0x1 |
| 2 | RG_TTL_STR_SET_A | TTL tx GroupA(PCLK,DE,D2,D5,D8,D11,D14,D17,D20,D23)driver capability set:0 = Normal;1 = Enhanced. | RW | 0x0 |
| 1 | RG_TTL_STR_SET_B | TTL tx GroupB(VS,D0,D3,D6,D9,D12,D15,D18,D21) drivercapability set:0 = Normal;1 = Enhanced. | RW | 0x0 |
| 0 | RG_TTL_STR_SET_C | TTL tx GroupC(HS,D1,D4,D7,D10,D13,D16,D19,D22) drivercapability set:0 = Normal;1 = Enhanced. | RW | 0x0 |

Default: 0x08

Device Address: 0x64 Offset Address: 0x60A9

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RG_TTL_PCLK_DLY_SEL[1:0] | TTL tx pclk channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps; | RW | 0x0 |
|  |  | 2'b11 = 400ps. |  |  |
| 5:4 | RG_TTL_VS_DLY_SEL[1:0] | TTL tx Vsync channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x1 |
| 3:2 | RG_TTL_HS_DLY_SEL[1:0] | TTL tx Hsync channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x2 |
| 1:0 | RG_TTL_DE_DLY_SEL[1:0] | TTL tx DE channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x3 |

Device Address: 0x64

Offset Address: 0x60AA

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RG_TTL_D0_DLY_SEL[1:0] | TTL tx D0 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x0 |
| 5:4 | RG_TTL_D1_DLY_SEL[1:0] | TTL tx D1 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x1 |
| 3:2 | RG_TTL_D2_DLY_SEL[1:0] | TTL tx D2 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x2 |
| 1:0 | RG_TTL_D3_DLY_SEL[1:0] | TTL tx D3 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x3 |

Default: 0x1B

Device Address: 0x64

Offset Address: 0x60AB

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RG_TTL_D4_DLY_SEL[1:0] | TTL tx D4 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x0 |
| 5:4 | RG_TTL_D5_DLY_SEL[1:0] | TTL tx D5 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x1 |
| 3:2 | RG_TTL_D6_DLY_SEL[1:0] | TTL tx D6 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x2 |
| 1:0 | RG_TTL_D7_DLY_SEL[1:0] | TTL tx D7 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x3 |

Default: 0x1B

Device Address: 0x64 Offset Address: 0x60AC

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RG_TTL_D8_DLY_SEL[1:0] | TTL tx D8 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x0 |
| 5:4 | RG_TTL_D9_DLY_SEL[1:0] | TTL tx D9 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x1 |
| 3:2 | RG_TTL_D10_DLY_SEL[1:0] | TTL tx D10 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x2 |
| 1:0 | RG_TTL_D11_DLY_SEL[1:0] | TTL tx D11 channel delay select:2'b00 = 100ps; | RW | 0x3 |
|  |  | 2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. |  |  |

Device Address: 0x64 Offset Address: 0x60AD

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RG_TTL_D12_DLY_SEL[1:0] | TTL tx D12 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x0 |
| 5:4 | RG_TTL_D13_DLY_SEL[1:0] | TTL tx D13 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x1 |
| 3:2 | RG_TTL_D14_DLY_SEL[1:0] | TTL tx D14 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x2 |
| 1:0 | RG_TTL_D15_DLY_SEL[1:0] | TTL tx D15 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x3 |

Default: 0x1B

Device Address: 0x64 Offset Address: 0x60AE

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RG_TTL_D16_DLY_SEL[1:0] | TTL tx D16 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x0 |
| 5:4 | RG_TTL_D17_DLY_SEL[1:0] | TTL tx D17 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x1 |
| 3:2 | RG_TTL_D18_DLY_SEL[1:0] | TTL tx D18 channel delay select:2'b00 = 100ps; | RW | 0x2 |
|  |  | 2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. |  |  |
| 1:0 | RG_TTL_D19_DLY_SEL[1:0] | TTL tx D19 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x3 |

Device Address: 0x64 Offset Address: 0x60AF

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RG_TTL_D20_DLY_SEL[1:0] | TTL tx D20 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x0 |
| 5:4 | RG_TTL_D21_DLY_SEL[1:0] | TTL tx D21 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x1 |
| 3:2 | RG_TTL_D22_DLY_SEL[1:0] | TTL tx D22 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x2 |
| 1:0 | RG_TTL_D23_DLY_SEL[1:0] | TTL tx D23 channel delay select:2'b00 = 100ps;2'b01 = 200ps;2'b10 = 300ps;2'b11 = 400ps. | RW | 0x3 |

Default: 0x1B

Device Address: 0x64 Offset Address: 0x60B0

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_LVDS_C_TX0_ISEL[3:0] | LVDS C channel d0 lane output current select:4'b0000 = 2.0mA;4'b0001 = 2.25mA;4'b0010 = 2.50mA;4'b0100 = 3.0mA;4'b1000 = 4.0mA;4'b1111 = 5.75mA; | RW | 0x6 |
|  |  | Step = 0.25mA;LVDS output swing = 100ohm * current. |  |  |
| 3:0 | RG_LVDS_C_TX1_ISEL[3:0] | LVDS C channel d1 lane output current select:4'b0000 = 2.0mA;4'b0001 = 2.25mA;4'b0010 = 2.50mA;4'b0100 = 3.0mA;4'b1000 = 4.0mA;4'b1111 = 5.75mA;Step = 0.25mA;LVDS output swing = 100ohm * current. | RW | 0x6 |

Device Address: 0x64 Offset Address: 0x60B1

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_LVDS_C_TX2_ISEL[3:0] | LVDS C channel d2 lane output current select:4'b0000 = 2.0mA;4'b0001 = 2.25mA;4'b0010 = 2.50mA;4'b0100 = 3.0mA;4'b1000 = 4.0mA;4'b1111 = 5.75mA;Step = 0.25mA;LVDS output swing = 100ohm * current. | RW | 0x6 |
| 3:0 | RG_LVDS_C_TXC_ISEL[3:0] | LVDS C channel clk lane output current select:4'b0000 = 2.0mA;4'b0001 = 2.25mA;4'b0010 = 2.50mA;4'b0100 = 3.0mA;4'b1000 = 4.0mA;4'b1111 = 5.75mA;Step = 0.25mA;LVDS output swing $= 100ohm * current$. | RW | 0x6 |

Default: 0x66

Device Address: 0x64 Offset Address: 0x60B2

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_LVDS_C_TX3_ISEL[3:0] | LVDS C channel d3 lane output current select:4'b0000 = 2.0mA;4'b0001 = 2.25mA;4'b0010 = 2.50mA;4'b0100 = 3.0mA;4'b1000 = 4.0mA; | RW | 0x6 |
|  |  | 4'b1111 = 5.75mA;Step = 0.25mA;LVDS output swing = 100ohm * current. |  |  |
| 3:0 | RG_LVDS_D_TX0_IS EL[3:0] | LVDS D channel d0 lane output current select:4'b0000 = 2.0mA;4'b0001 = 2.25mA;4'b0010 = 2.50mA;4'b0100 = 3.0mA;4'b1000 = 4.0mA;4'b1111 = 5.75mA;Step = 0.25mA;LVDS output swing = 100ohm * current. | RW | 0x6 |

Device Address: 0x64 Offset Address: 0x60B3

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_LVDS_D_TX1_IS EL[3:0] | LVDS D channel d1 lane output current select:4'b0000 = 2.0mA;4'b0001 = 2.25mA;4'b0010 = 2.50mA;4'b0100 = 3.0mA;4'b1000 = 4.0mA;4'b1111 = 5.75mA;Step = 0.25mA;LVDS output swing = 100ohm * current. | RW | 0x6 |
| 3:0 | RG_LVDS_D_TX2_IS EL[3:0] | LVDS D channel d2 lane output current select:4'b0000 = 2.0mA;4'b0001 = 2.25mA;4'b0010 = 2.50mA;4'b0100 = 3.0mA;4'b1000 = 4.0mA;4'b1111 = 5.75mA;Step = 0.25mA;LVDS output swing $= 100ohm * current$. | RW | 0x6 |

Default: 0x66

Device Address: 0x64 Offset Address: 0x60B4

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RG_LVDS_D_TXC_IS EL[3:0] | LVDS D channel clk lane output current select:4'b0000 = 2.0mA;4'b0001 = 2.25mA;4'b0010 = 2.50mA;4'b0100 = 3.0mA; | RW | 0x6 |
|  |  | 4'b1000 = 4.0mA;4'b1111 = 5.75mA;Step = 0.25mA;LVDS output swing = 100ohm * current. |  |  |
| 3:0 | RG_LVDS_D_TX3_IS EL[3:0] | LVDS D channel d3 lane output current select:4'b0000 = 2.0mA;4'b0001 = 2.25mA;4'b0010 = 2.50mA;4'b0100 = 3.0mA;4'b1000 = 4.0mA;4'b1111 = 5.75mA;Step = 0.25mA;LVDS output swing = 100ohm * current. | RW | 0x6 |

Device Address: 0x64 Offset Address: 0x60B5

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6:4 | RG_LVDS_C_TX0_VCOM_SEL[2:0] | LVDS C channel d0 lane common mode voltage select:$3'b000 = 1.00V$;$3'b001 = 1.05V$;$3'b010 = 1.10V$;$3'b100 = 1.20V$;$3'b111 = 1.35V$;Step = 50mV. | RW | 0x4 |
| 3:2 | RESERVED |  | RO | 0x0 |
| 1 | RG_LVDS_C_TX0_POL_SEL | LVDS C channel d0 lane polarity select:0 = None swap;1 = Swap. | RW | 0x0 |
| 0 | RG_LVDS_C_TX0_RTAIL_EN | LVDS C channel d0 lane driver tail resistor enable control:0 = Disable;1 = Enable. | RW | 0x1 |

Default: 0x41

Device Address: 0x64 Offset Address: 0x60B6

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6:4 | RG_LVDS_C_TX1_VCOM_SEL[2:0] | LVDS C channel d1 lane common mode voltage select:3'b000 = 1.00V;3'b001 = 1.05V; | RW | 0x4 |
|  |  | 3'b010 = 1.10V;3'b100 = 1.20V;3'b111 = 1.35V;Step = 50mV. |  |  |
| 3:2 | RESERVED |  | RO | 0x0 |
| 1 | RG_LVDS_C_TX1_POL_SEL | LVDS C channel d1 lane polarity select:0 = None swap;1 = Swap. | RW | 0x0 |
| 0 | RG_LVDS_C_TX1_RTAIL_EN | LVDS C channel d1 lane driver tail resistor enable control:0 = Disable;1 = Enable. | RW | 0x1 |

Device Address: 0x64 Offset Address: 0x60B7

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6:4 | RG_LVDS_C_TX2_VCOM_SEL[2:0] | LVDS C channel d2 lane common mode voltage select:$3'b000 = 1.00V$;$3'b001 = 1.05V$;$3'b010 = 1.10V$;$3'b100 = 1.20V$;$3'b111 = 1.35V$;Step = 50mV. | RW | 0x4 |
| 3:2 | RESERVED |  | RO | 0x0 |
| 1 | RG_LVDS_C_TX2_POL_SEL | LVDS C channel d2 lane polarity select:0 = None swap;1 = Swap. | RW | 0x0 |
| 0 | RG_LVDS_C_TX2_RTAIL_EN | LVDS C channel d2 lane driver tail resistor enable control:0 = Disable;1 = Enable. | RW | 0x1 |

Default: 0x41

Device Address: 0x64 Offset Address: 0x60B8

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RG_LVDS_C_TXC_POL_SEL | LVDS C channel clk lane polarity select:0 = None swap;1 = Swap. | RW | 0x0 |
| 6:4 | RG_LVDS_C_TXC_VCOM_SEL[2:0] | LVDS C channel clk lane common mode voltage select:3'b000 = 1.00V; | RW | 0x4 |
|  |  | 3'b001 = 1.05V;3'b010 = 1.10V;3'b100 = 1.20V;3'b111 = 1.35V;Step = 50mV. |  |  |
| 3 | RG_LVDS_C_TXC_RTAIL_EN | LVDS C channel clk lane driver tail resistor enable control:0 = Disable;1 = Enable. | RW | 0x1 |
| 2:0 | RG_LVDS_C_TXC_CLK_DLY_SEL[2:0] | LVDS C channel clk lane lvdsclk output delay control:3'b000 = output low voltage;3'b001 = 1 seril clk;3'b010 = 2 seril clk;3'b011 = 3 seril clk;3'b100 = 4 seril clk;3'b101 = 5 seril clk;3'b110 = 6 seril clk;3'b111 = 7 seril clk. | RW | 0x4 |

Device Address: 0x64 Offset Address: 0x60B9

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6:4 | RG_LVDS_C_TX3_VCOM_SEL[2:0] | LVDS C channel d3 lane common mode voltage select:$3'b000 = 1.00V$;$3'b001 = 1.05V$;$3'b010 = 1.10V$;$3'b100 = 1.20V$;$3'b111 = 1.35V$;Step = 50mV. | RW | 0x4 |
| 3:2 | RESERVED |  | RO | 0x0 |
| 1 | RG_LVDS_C_TX3_POL_SEL | LVDS C channel d3 lane polarity select:0 = None swap;1 = Swap. | RW | 0x0 |
| 0 | RG_LVDS_C_TX3_RTAIL_EN | LVDS C channel d3 lane driver tail resistor enable control:0 = Disable;1 = Enable. | RW | 0x1 |

Default: 0x41

Device Address: 0x64 Offset Address: 0x60BA

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x2 |
| 4 | RG_LVDS_C_IBIAS_ABS_EN | LVDS C channel absolute bias current enable control:0 = Disable;1 = Enable. | RW | 0x0 |
| 3 | RG_LVDS_C_IBIAS_RELA_EN | LVDS C channel relative bias current enable control:0 = Disable;1 = Enable. | RW | 0x0 |
| 2 | RG_LVDS_C_PD | LVDS C channel power down control:0 = Normal work;1 = Power down. | RW | 0x1 |
| 1 | RG_LVDS_C_TEST_EN | LVDS C channel test signal output enable control:0 = Disable;1 = Enable. | RW | 0x0 |
| 0 | RG_LVDS_C_IBIAS_RELA_1P125_EN | LVDS C channel relative current bias 1,125X enable control:0 = Disable;1 = Enable. | RW | 0x0 |

Default: 0x44

Device Address: 0x64 Offset Address: 0x60BB

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6:4 | RG_LVDS_D_TX0_VCOM_SEL[2:0] | LVDS D channel d0 lane common mode voltage select:3'b000 = 1.00V;3'b001 = 1.05V;3'b010 = 1.10V;3'b100 = 1.20V;3'b111 = 1.35V;Step = 50mV. | RW | 0x4 |
| 3:2 | RESERVED |  | RO | 0x0 |
| 1 | RG_LVDS_D_TX0_POL_SEL | LVDS D channel d0 lane polarity select:0 = None swap;1 = Swap. | RW | 0x0 |
| 0 | RG_LVDS_D_TX0_RTAIL_EN | LVDS D channel d0 lane driver tail resistor enable control:0 = Disable;1 = Enable. | RW | 0x1 |

Default: 0x41

Device Address: 0x64

Offset Address: 0x60BC

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6:4 | RG_LVDS_D_TX1_VCOM_SEL[2:0] | LVDS D channel d1 lane common mode voltage select:3'b000 = 1.00V;3'b001 = 1.05V;3'b010 = 1.10V;3'b100 = 1.20V;3'b111 = 1.35V;Step = 50mV. | RW | 0x4 |
| 3:2 | RESERVED |  | RO | 0x0 |
| 1 | RG_LVDS_D_TX1_POL_SEL | LVDS D channel d1 lane polarity select:0 = None swap;1 = Swap. | RW | 0x0 |
| 0 | RG_LVDS_D_TX1_RTAIL_EN | LVDS D channel d1 lane driver tail resistor enable control:0 = Disable;1 = Enable. | RW | 0x1 |

Default: 0x41

Device Address: 0x64

Offset Address: 0x60BD

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6:4 | RG_LVDS_D_TX2_VCOM_SEL[2:0] | LVDS D channel d2 lane common mode voltage select:$3'b000 = 1.00V$;$3'b001 = 1.05V$;$3'b010 = 1.10V$;$3'b100 = 1.20V$;$3'b111 = 1.35V$;Step = 50mV. | RW | 0x4 |
| 3:2 | RESERVED |  | RO | 0x0 |
| 1 | RG_LVDS_D_TX2_POL_SEL | LVDS D channel d2 lane polarity select:0 = None swap;1 = Swap. | RW | 0x0 |
| 0 | RG_LVDS_D_TX2_RTAIL_EN | LVDS D channel d2 lane driver tail resistor enable control:0 = Disable;1 = Enable. | RW | 0x1 |

Default: 0x41

Device Address: 0x64

Offset Address: 0x60BE

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RG_LVDS_D_TXC_POL_SEL | LVDS D channel clk lane polarity select:0 = None swap;1 = Swap. | RW | 0x0 |
| 6:4 | RG_LVDS_D_TXC_VCOM_SEL[2:0] | LVDS D channel clk lane common mode voltage select:3'b000 = 1.00V;3'b001 = 1.05V;3'b010 = 1.10V;3'b100 = 1.20V;3'b111 = 1.35V;Step = 50mV. | RW | 0x4 |
| 3 | RG_LVDS_D_TXC_RTAIL_EN | LVDS D channel clk lane driver tail resistor enable control:0 = Disable;1 = Enable. | RW | 0x1 |
| 2:0 | RG_LVDS_D_TXC_CLK_DLY_SEL[2:0] | LVDS D channel clk lane lvdsclk output delay control:3'b000 = output low voltage;3'b001 = 1 seril clk;3'b010 = 2 seril clk;3'b011 = 3 seril clk;3'b100 = 4 seril clk;3'b101 = 5 seril clk;3'b110 = 6 seril clk;3'b111 = 7 seril clk. | RW | 0x4 |

Default: 0x4C

Device Address: 0x64 Offset Address: 0x60BF

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6:4 | RG_LVDS_D_TX3_VCOM_SEL[2:0] | LVDS D channel d3 lane common mode voltage select:3'b000 = 1.00V;3'b001 = 1.05V;3'b010 = 1.10V;3'b100 = 1.20V;3'b111 = 1.35V;Step = 50mV. | RW | 0x4 |
| 3:2 | RESERVED |  | RO | 0x0 |
| 1 | RG_LVDS_D_TX3_POL_SEL | LVDS D channel d3 lane polarity select:0 = None swap; | RW | 0x0 |
|  |  | 1 = Swap. |  |  |
| 0 | RG_LVDS_D_TX3_RTAIL_EN | LVDS D channel d3 lane driver tail resistor enable control:0 = Disable;1 = Enable. | RW | 0x1 |

Device Address: 0x64 Offset Address: 0x60C0

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4 | RG_LVDS_D_IBIAS_ABS_EN | LVDS D channel absolute bias current enable control:0 = Disable;1 = Enable. | RW | 0x0 |
| 3 | RG_LVDS_D_IBIAS_RELA_EN | LVDS D channel relative bias current enable control:0 = Disable;1 = Enable. | RW | 0x0 |
| 2 | RG_LVDS_D_PD | LVDS D channel power down control:0 = Normal work;1 = Power down. | RW | 0x1 |
| 1 | RG_LVDS_D_TEST_EN | LVDS D channel test signal output enable control:0 = Disable;1 = Enable. | RW | 0x0 |
| 0 | RG_LVDS_D_IBIAS_RELA_1P125_EN | LVDS D channel relative current bias 1.125X enable control:0 = Disable;1 = Enable. | RW | 0x0 |

Default: 0x04

Device Address: 0x64 Offset Address: 0x60F0

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RESERVED |  | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8000

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RESERVED |  | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8001

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RESERVED |  | RO | 0x0 |
| 5:0 | DIV_RATIO[5:0] | Divider ratio of acr audio pll. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8002

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RESERVED |  | RO | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8003

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RESERVED |  | RO | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8004

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4 | RGOD_N_CTS_UNST B | Indicator of "unstable N/CTS". | RO | 0x0 |
| 3 | RGOD_FIFO_ABNM | Indicator of "audio FIFO in abnormal state (empty/full)". | RO | 0x0 |
| 2 | RGOD_AUDIO_MUTE | Device's content stream is muted. | RO | 0x0 |
| 1 | RGOD_ACR_K_ERR |  | RO | 0x0 |
| 0 | RGOD_ACR_LOCK |  | RO | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8005

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGD_CDR_PN_SW | HDMI RX PN swap setting. | RW | 0x0 |
| 6 | RGD_CDR_OE_SW | HDMI RX odd/even data swap enable. | RW | 0x0 |
| 5 | RGD_HS_POL_ADJ | HSYNC polarity adjustment:0 = No adjustment;1 = Adjustment applied. | RW | 0x0 |
| 4 | RGD_VS_POL_ADJ | VSYNC polarity adjustment:0 = No adjustment;1 = Adjustment applied. | RW | 0x0 |
| 3 | RGD_HDMI_FILT_EN | HDMI RX control signal(sync and de) filter enable. | RW | 0x0 |
| 2 | RGD_HDMI_MODE_DET_MODE | HDMI RX hdmi_mode detect mode select. | RW | 0x0 |
| 1 | RGD_RX_SW_HDMI_MODE_SEL | HDMI RX hdmi_mode mode select:0 = Hardware control;1 = Software control. | RW | 0x0 |
| 0 | RGD_SOFT_RX_HDMI_MODE | HDMI RX hdmi_mode software setting. | RW | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8006

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RESERVED |  | RO | 0x0 |
| 5:4 | RGD_OUT_DISABLE_SEL[1:0] | The select of HDMI output delay when input is stable:2'b00 = No delay;2'b01 = Delay 64 video field;2'b10 = Delay 128 video field;2'b11 = Delay 256 video field. | RW | 0x0 |
| 3 | RGD_SOFT_RX_HPD | HDMI RX HPD software setting. | RW | 0x1 |
| 2:0 | RGD_CDR_CH_SW[2:0] |  | RW | 0x0 |

Device Address: 0x64 Offset Address: 0x8007

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RGD_SD_EN[3:0] | I2S output enable:4'b0001 = Enable I2S output channel 0;4'b0011 = Enable I2S output channel 0/1;4'b0111 = Enable I2S output channel 0/1/2;4'b1111 = Enable I2S output channel 0/1/2/3;4'b0000 = Disable all I2S output channels. | RW | 0xF |
| 3 | RGD_WS_SWAP | I2S WS swapping:0 = Disable;1 = Enable. | RW | 0x0 |
| 2 | RGD_SCK_INVT | I2S SCK polarity inversion:0 = Disable;1 = Enable. | RW | 0x1 |
| 1:0 | RGD_I2S_MODE[1:0] | I2S SD justification:00 = Right justified;01 = Left justified;10 = Left justified(I2S compatible);11 = Reserved. | RW | 0x2 |

Default: 0xF6

Device Address: 0x64 Offset Address: 0x8008

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGD_SPDIF_EN | S/PDIF audio stream output enable:0 = Disable;1 = Enable. | RW | 0x1 |
| 6:5 | RGD_ECC_ERR_MASK_SEL[1:0] | The duration of ecc error flag:2'b00 = less than one video field;2'b01 = 64 video field;2'b10 = 128 video field;2'b11 = 256 video field. | RW | 0x0 |
| 4:0 | RGD_OVERFLOW_T | Audio FIFO overflow threshold setting, used for | RW | 0x0F |
|  | HLD[4:0] | generating almost full/empty flags. |  |  |

Device Address: 0x64

Offset Address: 0x800B

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RGD_DLL_OSC_MOD_INIT_SEL[2:0] | Initial oscillator modulus selection:$3'b000 = 128$;$3'b001 = 256$;$3'b010 = 512$;$3'b011 = 768$;$3'b100 = 1024$;$3'b101 = 2048$;$3'b110 = 4096$;$3'b111 = 8192.$ | RW | 0x3 |
| 4:0 | RGD_DLL_EXIT_LOCK_CRIT[4:0] |  | RW | 0x03 |

Default: 0x63

Device Address: 0x64

Offset Address: 0x8011

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:2 | RESERVED |  | RO | 0x00 |
| 1:0 | RGOD_FS_VAL[9:8] | HDMI audio frequency sample detect result(kHz). | RO | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8012

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_FS_VAL[7:0] | HDMI audio frequency sample detect result(kHz). | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8013

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RESERVED |  | RO | 0x0 |
| 5 | RGOD_AUD_DATA_ERR | Audio data error detect:0 = Audio error is not detected;1 = Audio error is detected. | RO | 0x0 |
| 4 | RGOD_AUDIO_DETECT | Audio detect:0 = Audio is not detected;1 = Audio is detected. | RO | 0x0 |
| 3 | RGOD_ECC_ERR | ECC error detect:0 = ECC error is not detected;1 = ECC error is detected. | RO | 0x0 |
| 2 | SIG_HDMI_MODE | HDMI RX hdmi_mode setting.0 = DVI input;1 = HDMI input. | RO | 0x0 |
| 1 | RGOD_HDMI_MODE | HDMI mode detection for HDMI input: | RO | 0x0 |
|  | _DET | 0 = DVI mode;1 = HDMI mode. |  |  |
| 0 | RGOD_HSYNC_DET | Hsync is detected, and is stable:0 = No hsync detected or not stable1 = Hsync is detected, and is stable. | RO | 0x0 |

Device Address: 0x64 Offset Address: 0x8014

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4 | RGOD_PKT_LAYOUT | Audio related layout decoded from packet. | RO | 0x0 |
| 3:0 | RGOD_CD_HOLD_MUX[3:0] | HDMI used color depth setting. | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8015

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGOD_PKT_SET_AVMUTE | SET_AVMUTE decoded from GCP packet. | RO | 0x0 |
| 6 | RGOD_PKT_CLEAR_AVMUTE | CLEAR_AVMUTE decoded from GCP packet. | RO | 0x0 |
| 5 | RGOD_PKT_GCP_RDY | GCP packet ready flag. | RO | 0x0 |
| 4 | RGOD_DEFAULT_PHASE_HOLD | See HDMI specification in section 6.5.3. | RO | 0x0 |
| 3:0 | RGOD_PKT_ASP_SAMPLE_PRES[3:0] | Audio sample packet sample present SPx. | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8016

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RGOD_CD_HOLD[3:0] | HDMI RX de-packet color depth. | RO | 0x0 |
| 3:0 | RGOD_PP_HOLD[3:0] | HDMI RX de-packet pixel packing phase. | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8017

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGOD_VID_HSPOL | HDMI RX detected hsync polarity. | RO | 0x0 |
| 6 | RGOD_VID_VSPOL | HDMI RX detected vsync polarity. | RO | 0x0 |
| 5 | RGOD_TMDS_PCLK_FULL | HDMI RX video generation fifo full status. | RO | 0x0 |
| 4 | RGOD_TMDS_PCLK_EMPTY | HDMI RX video generation fifo empty status. | RO | 0x0 |
| 3 | RGOD_AUD_FULL | Audio FIFO full status. | RO | 0x0 |
| 2 | RGOD_AUD_EMPTY | Audio FIFO empty status. | RO | 0x0 |
| 1 | RGOD_AUD_ALMOST_FULL | Audio FIFO almost full status. | RO | 0x0 |
| 0 | RGOD_AUD_ALMOST_EMPTY | Audio FIFO almost empty status. | RO | 0x0 |

Device Address: 0x64 Offset Address: 0x8018

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6 | RGOD_VIC_CHG | HDMI RX de-packet VIC is changed. | RO | 0x0 |
| 5 | RGOD_CH_STA_A | Use of channel status blobk, "1" for professional use of channel stauts block. | RO | 0x0 |
| 4 | RGOD_CH_STA_B | Linear PCM identification:0 = Audio sample word represents linear PCM sample;1 = Audio sample word used for purposes other than linear PCM sample. | RO | 0x0 |
| 3:0 | RGOD_CH_STA_FREQ[3:0] | Audio sampling frequency:0001 = Sampling frequency not indicated;0011 = 32kHz;1110 = 192kHz;1010 = 96kHz;0010 = 48kHz;0110 = 24kHz;1100 = 176kHz;1000 = 88.2kHz;0000 = 44.1kHz;All other combinations are reserved and shall not be used until further defined. | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8019

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PREAM_PC[15 :8] | Burst-preamble consisting of four 16-bit words(Pc) which indicate the type of audio. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x801A

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PREAM_PC[7:0] | Burst-preamble consisting of four 16-bit words(Pc) which indicate the type of audio. | RO | 0x00 |
| 7 | RESERVED |  | RO | 0x0 |
| 6:5 | RGD_IN_PIXEL_RPT[1:0] | Setting input pixel repeat times:00/10 = No pixel repeat;01 = Input 2 times pixel repeat;11 = Input 4 times pixel repeat. | RW | 0x0 |
| 4 | RGD_DEFAULT_PHASE_EN | Software default phase enable. | RW | 0x0 |
| 3 | RGD_PHASE_DEC2 | Phase contol. | RW | 0x0 |
| 2 | RGD_PHASE_DEC1 | Phase contol. | RW | 0x0 |
| 1 | RGD_PHASE_INC2 | Phase contol. | RW | 0x0 |
| 0 | RGD_PHASE_INC1 | Phase contol. | RW | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x801B

Device Address: 0x64 Offset Address: 0x801C

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4 | RGD_SOFT_CD_SEL | Software color depth setting enable:0 = Hardware control;1 = Software contrlo. | RW | 0x0 |
| 3:0 | RGD_SOFT_CD[3:0] | Soft color depth setting:4 = 8 bit;5 = 10 bit;6 = 12 bit;7 = 16 bit;Other = 8 bit. | RW | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x801D

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RESERVED |  | RO | 0x0 |
| 5 | RGD_PI_SELF_SHIFT_EN | PI auto-detected zone change by PI encode block: 0 = This function is not used;1 = This function is used. | RW | 0x0 |
| 4 | RGD_DBG_MODE | 0 = Normal operation;1 = CDR debug mode. | RW | 0x0 |
| 3:0 | RGD_CDR_LOOP_DLY[3:0] | Number of cycles for which the accumulator should wait to receive the correct voting results (automatically clipped to 1 when this parameter equals 0). | RW | 0x4 |

Default: 0x04

Device Address: 0x64 Offset Address: 0x8027

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RESERVED |  | RO | 0x0 |
| 5 | RGD_FORCE_HEW_ADJ | Set to skip EQ scanning and directly force EQ adjustment for HEW change. | RW | 0x0 |
| 4 | RGD_HEW_CHG_RST_EN |  | RW | 0x0 |
| 3 | RGD_CLK_DET_RST_EN | Set to enable auto reset for CLK_DET de-assertion. | RW | 0x0 |
| 2 | RGD_FREQ_CHG_RST_EN | Set to enable auto reset for FREQ_CHG assertion. | RW | 0x0 |
| 1 | RGD_SYNC_LOST_RST_EN | Set to enable auto reset for PI_SYNC_LOST assertion. | RW | 0x0 |
| 0 | RGD_CDR_TIME_OUT_EN | Set to enable time out event generation when waiting for CDR_LOCK during equalization scanning (may only be enabled when EQ_RST_LOCK_EN=1). | RW | 0x1 |

Device Address: 0x64 Offset Address: 0x8028

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RGD_SW_CDR_FILT_SET[3:0] | Software CDR filter setting | RW | 0x4 |
| 3:0 | RGD_EQ3_SET_LOAD[3:0] |  | RW | 0xF |

Default: 0x4F

Device Address: 0x64 Offset Address: 0x802C

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RGD_FREQ_CHG_CRIT[1:0] | 2'b00 = freq_chg asserts when f(clk_ut) > 4.095Mhz;2'b01 = freq_chg asserts when f(clk_ut) > 2.047Mhz;2'b10 = freq_chg asserts when f(clk_ut) > 1.023Mhz;2'b11 = freq_chg asserts when f(clk_ut) > 511khz. | RW | 0x0 |
| 5:4 | RGD_CLK_STABLE_OPT[1:0] | 2'b00 = CLK_DET;2'b01 = ~FREQ_CHG;2'b10 = CLK_DET &amp; (~FREQ_CHG);2'b11 = CLK_DET &amp; (~FREQ_CHG). | RW | 0x2 |
| 3 | RGD_CDR_BW_ADA P_EN | Set to enable CDR bandwidth adaptation | RW | 0x0 |
| 2:0 | RGD_FREQ_CMP_SE L[2:0] | Comparand selection for TMDS frequency difference calculation:3'b000 = Use freq_cnt_sys_dly1 as comparand; | RW | 0x5 |
|  |  | 3'b001 = Use freq_cnt_sys_dly2 as comparand;3'b010 = Use freq_cnt_sys_dly3 as comparand;3'b011 = Use freq_cnt_sys_dly4 as comparand;3'b100 = Use freq_cnt_sys_dly5 as comparand. |  |  |

Device Address: 0x64 Offset Address: 0x802D

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4:0 | RGD_SW_EQ_INDEX_CH0[4:0] | Software value set for equalization index for data channel 0. | RW | 0x02 |

Default: 0x02

Device Address: 0x64 Offset Address: 0x802E

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4:0 | RGD_SW_EQ_INDEX_CH1[4:0] | Software value set for equalization index for data channel 1. | RW | 0x02 |

Default: 0x02

Device Address: 0x64 Offset Address: 0x802F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4:0 | RGD_SW_EQ_INDEX_CH2[4:0] | Software value set for equalization index for data channel 2. | RW | 0x02 |

Default: 0x02

Device Address: 0x64 Offset Address: 0x8043

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGOD_CLK_DET | 0 = No activity on input TMDS CLOCK line;1 = Activities on input TMDS CLOCK line detected. | RO | 0x0 |
| 6:3 | RGOD_EQ_LOOP_ACT[2:0] |  | RO | 0x0 |
| 2:0 | RGOD_EQ_SCANNING_DONE[2:0] | Indication of "equalization scanning done". | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8044

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGOD_FREQ_CHG | IC internal use only, SW can not capture its status:0 = RX frequencies not changed;1 = RX frequencies changed. | RO | 0x0 |
| 6:4 | RGOD_HEW_CHG_TOO_MUCH[2:0] | Indication of "half eye width changed too much". | RO | 0x0 |
| 3 | RGOD_CLK_STABLE | Clock stable status indicator: | RO | 0x0 |
|  |  | RG_CLK_STABLE_OPT[1:0]:2'b00 = CLK_DET;2'b01 = ~FREQ_CHG;2'b10 = CLK_DET &amp; (~FREQ_CHG);2'b11 = CLK_DET &amp; (~FREQ_CHG). |  |  |
| 2:0 | RGOD_FREQ_IN_KHZ[18:16] | TMDS clock frequency indicator (unit: kHz). | RO | 0x0 |

Device Address: 0x64

Offset Address: 0x8045

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_FREQ_IN_KHZ[15:8] | TMDS clock frequency indicator (unit: kHz). | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8046

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_FREQ_IN_KHZ[7:0] | TMDS clock frequency indicator (unit: kHz). | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8049

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_SOFT_N[15:8] | Software N. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x804A

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_SOFT_N[7:0] | Software N. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x804B

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RESERVED |  | RO | 0x0 |
| 3:0 | RGD_SOFT_CTS[19:16] | Software CTS. | RW | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x804C

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_SOFT_CTS[15:8] | Software CTS. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x804D

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_SOFT_CTS[7:0] | Software CTS. | RW | 0x00 |
| 7 | RESERVED |  | RO | 0x0 |
| 6:0 | RGD_SOFT_VIC[6:0] | Software VIC. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x804E

Device Address: 0x64 Offset Address: 0x804F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6:4 | RGD_ACR_KP_SEL[2:0] | Proportional gain selection:$3'b000 = 0 (disable proportional path);$$3'b001 = 2^3;$$3'b010 = 2^4;$$3'b011 = 2^5;$$3'b100 = 2^6;$$3'b101 = 2^7;$$3'b110 = 2^8;$$3'b111 = 2^9.$ | RW | 0x4 |
| 3 | RGD_SOFT_N_CTS_SEL | N/CTS generation mode:0 = Hardware generation;1 = Software setting. | RW | 0x0 |
| 2 | RGD_N_RST_EN |  | RW | 0x1 |
| 1 | RGD_VIC_RST_EN |  | RW | 0x1 |
| 0 | RGD_ACR_STA_OPT |  | RW | 0x0 |

Default: 0x46

Device Address: 0x64 Offset Address: 0x8053

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4 | RGD_DITHER_EN | Dither generator enable:0 = Disable;1 = Enable. | RW | 0x0 |
| 3:2 | RGD_DIFF_ORD_SEL[1:0] |  | RW | 0x3 |
| 1:0 | RGD_SDM_ORD_SEL[1:0] |  | RW | 0x2 |

Default: 0x0E

Device Address: 0x64 Offset Address: 0x8054

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RGD_DIV_RATIO_SEL | PLL divide ratio source selction:0 = PLL divide ratio from internal ACR logic;1 = PLL divide ratio from DIV_RATIO_EXT. | RW | 0x0 |
| 6 | RESERVED |  | RO | 0x0 |
| 5:0 | RGD_DIV_RATIO_EX | Set divider ratio of acr audio pll. | RW | 0x0A |
|  | T[5:0] |  |  |  |

Device Address: 0x64

Offset Address: 0x8055

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4 | RGD_ICP_SETTING_SRC | PLL charge pump current setting source:0 = ICP set by ACR integral M output;1 = ICP set by ICP_SETTING. | RW | 0x0 |
| 3:0 | RGD_ICP_SETTING[3 :0] | PLL charge pump current setting. The PLL charge pump current is selected by the value. | RW | 0x4 |

Default: 0x04

Device Address: 0x64

Offset Address: 0x8063

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_AUD_PB1[7:0] | Reference HDMI specification 8.2.2. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8064

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_AUD_PB2[7:0] | Reference HDMI specification 8.2.2. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8065

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_AUD_PB3[7:0] | Reference HDMI specification 8.2.2. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8066

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_AUD_PB4[7:0] | Reference HDMI specification 8.2.2. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8067

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_AUD_PB5[7:0] | Reference HDMI specification 8.2.2. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8068

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_VSI_PB1[7:0] | Reference HDMI specification 8.2.3. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8069

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_VSI_PB2[7:0] | Reference HDMI specification 8.2.3. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x806A

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_VSI_PB3[7:0] | Reference HDMI specification 8.2.3. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x806B

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_VSI_PB4[7:0] | Reference HDMI specification 8.2.3. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x806C

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_VSI_PB5[7:0] | Reference HDMI specification 8.2.3. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x806D

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_VSI_PB6[7:0] | Reference HDMI specification 8.2.3. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x806E

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_VSI_PB7[7:0] | Reference HDMI specification 8.2.3. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x806F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_VSI_PB8[7:0] | Reference HDMI specification 8.2.3. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8070

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_VSI_PB9[7:0] | Reference HDMI specification 8.2.3. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8071

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_AVI_PB1[7:0] | Packet byte 1 of AVI information:{0,Y1,Y0,A0,B1,B0,S1,S0}:{Y1,Y0}:2'b00 = RGB;2'b01 = YCbCr 422;2'b10 = YCbCr 444;2'b11 = Future. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8072

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_AVI_PB2[7:0] | Packet byte 2 of AVI information:{C1,C0,M1,M0,R3,R2,R1,R0}:{C1,C0}:2'b00 = No data;2'b01 = ITU601;2'b10 = ITU709;2'b11 = Reserved. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8073

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_AVI_PB3[7:0] | Packet byte 3 of AVI information:{ITC,EC2,EC1,EC0,Q1,Q0,SC1,SC0}. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8074

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_AVI_PB4[7:0] | Packet byte 4 of AVI information:{0,VIC[6:0]} | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8075

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_AVI_PB5[7:0] | Packet byte 5 of AVI information:$\{0,0,0,0,PR3,PR2,PR1,PR0\}:$$\{PR3,PR2,PR1,PR0\}:$$4'd0 = No Repetition;$$2'd1 = Pixel sent 2 times;$$2'd2 = Pixel sent 3 times;$$2'd3 = Pixel sent 4 times;$...... | RO | 0x00 |
| 7:4 | RESERVED |  | RO | 0x0 |
| 3:0 | RGOD_PKT_N[19:16] | N value extracted from ACR packet. | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8076

Device Address: 0x64 Offset Address: 0x8077

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_N[15:8] | N value extracted from ACR packet. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8078

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_N[7:0] | N value extracted from ACR packet. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8079

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RESERVED |  | RO | 0x0 |
| 3:0 | RGOD_PKT_CTS[19:16] | CTS value extracted from ACR packet. | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x807A

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_CTS[15:8] | CTS value extracted from ACR packet. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x807B

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_PKT_CTS[7:0] | CTS value extracted from ACR packet. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x807E

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RESERVED |  | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x807F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | DA_RXPLL_CDSEL[1:0] | Hardware control rxpll color depth setting. | RO | 0x0 |
| 5:0 | DA_RXPLL_VCOCUR_SET[5:0] | Hardware control rxpll vco current select. | RO | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x8080

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_RXPLL_TIMER_ | The cycle number setting of sysclk for timer. | RW | 0xFA |
|  | SET[7:0] |  |  |  |

Device Address: 0x64

Offset Address: 0x8081

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_RXPLL_WAIT_SET[7:0] | The cycle number setting of sysclk for wait time. | RW | 0x1F |

Default: 0x1F

Device Address: 0x64

Offset Address: 0x8087

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RESERVED |  | RO | 0x0 |
| 5 | LVDSPLL_LOCK_OUT | Output LVDSPLL lock status. | RO | 0x0 |
| 4 | RXPLL_LOCK_OUT | Output RXPLL lock status. | RO | 0x0 |
| 3 | RGOD_RXPLL_CAL_DONE | Output RXPLL vco cur_sel calibration done status. | RO | 0x0 |
| 2 | RGOD_RXPLL_CAL_FAIL | Output RXPLL vco cur_sel calibration fail status. | RO | 0x0 |
| 1 | RGOD_RXPLL_MIN_LOCK | RXPLL sometimes lock when the vco cur_sel is set from 0x00-0x3f. | RO | 0x0 |
| 0 | RGOD_RXPLL_MAX_LOCK | RXPLL sometimes lock when the vco cur_sel is set from 0x00-0x3f. | RO | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x808E

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | RESERVED |  | RO | 0x0 |
| 3 | RGD_EDID_OFST_AUTO_RST_EN | Set to enable EDID offset address auto-reset to 0x08 @ valid stop condition | RW | 0x0 |
| 2 | RGD_DIS_RX_DDC_INTF | Set to disable DDC interface EDID shadow. | RW | 0x0 |
| 1 | RGD_DIS_RX_DDC_60 | Disable the device address 0x60 DDC i2c slave.0 = Normal(i2c slave is acknowledge device address 0x60);1 = Disable(i2c slave is not acknowledge device address 0x60). | RW | 0x1 |
| 0 | RGD_ACCS_EDID_EN | EDID shadow operation enable. | RW | 0x0 |

Default: 0x02

Device Address: 0x64

Offset Address: 0x808F

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGD_ACCS_EDID_INIT_ADDR[7:0] | EDID shadow initial offset address from which EDID data write operation will be started. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8090

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | RGOD_EDID_RDATA[7:0] | EDID data sequence written to or read from the selected EDID shadow. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x8091

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:2 | RESERVED |  | RO | 0x00 |
| 1 | CEC_INTERRUPT | CEC interrupt output status. | RO | 0x0 |
| 0 | SIG_DEF_EDID_VALID | Indicates that the internal EDID is valid. | RO | 0x0 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80A0

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | ENCK[7:0] | Reserved. | RW | 0x85 |

Default: 0x85

Device Address: 0x64

Offset Address: 0x80A1

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CLK_PRESCL[15:8] | Prescaling factor of frequency of I2C master SCL.$CLK\_PRESCL = TSCL / (25 * TSYSCLK) - 1$. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80A2

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CLK_PRESCL[7:0] | Prescaling factor of frequency of I2C master SCL.$CLK\_PRESCL = TSCL / (25 * TSYSCLK) - 1$. | RW | 0x09 |

Default: 0x09

Device Address: 0x64

Offset Address: 0x80A3

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  |  | 0x0 |
| 6 | USE_EXT_KEY | 0 = Use internal HDCP Key;1 = Use external HDCP Key stored in the EEPROM. | RW | 0x0 |
| 5 | LOAD_KEY_EN |  | RW | 0x0 |
| 4 | LOAD_KEY_MODE |  | RW | 0x1 |
| 3:0 | RESERVED |  |  | 0x03 |

Default: 0x13

Device Address: 0x64

Offset Address: 0x80AE

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  |  | 0x0 |
| 4:0 | RXDDC_GLCH_FILT_ | Set the glitch filtering width (i.e. number of system | RW | 0x06 |
|  | WTH[4:0] | clock cycles) for RX DDC slave. |  |  |

Device Address: 0x64

Offset Address: 0x80AF

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  |  | 0x0 |
| 4:0 | RXDDC_SCL_POS_DLY[4:0] | Set the internal delay (i.e. number of system clock cycles) for positive edge of RX DDC slave SCL line. | RW | 0x02 |

Default: 0x02

Device Address: 0x64

Offset Address: 0x80B0

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  |  | 0x0 |
| 4:0 | RXDDC_SDA_DUAL_DLY[4:0] | Set the internal delay (i.e. number of system clock cycles) for dual (positive &amp; negative) edges of RX_ DDC slave SDA line. | RW | 0x05 |

Default: 0x05

Device Address: 0x64

Offset Address: 0x80B1

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  |  | 0x0 |
| 4:0 | RXDDC_SDA_OUT_DLY[4:0] | Set the output delay (i.e. number of system clock cycles) for RX DDC slave SDA line. | RW | 0x01 |

Default: 0x01

Device Address: 0x64

Offset Address: 0x80B2

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | HDCP_AUTO_CTRL_EN | Set to enable HDCP automatic control. | RW | 0x1 |
| 6 | DIS_HDCP_DEV_AUTO_EN | Set to enable auto function of DIS_HDCP_DEV. | RW | 0x1 |
| 5 | DIS_HDCP_DEV | Set to disable HDCP slave. | RW | 0x0 |
| 4 | HDCP_OFST_AUTO_RST_EN |  | RW | 0x1 |
| 3:0 | RESERVED |  | RW | 0 |

Default: 0xD0

Device Address: 0x64

Offset Address: 0x80C0

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | DEF_KEY_VALID | Indicates that the internal HDCP Key is valid. | RO | 0x0 |
| 6 | KEY_EPR_NO_ACK | Indicates that no acknowledge was received from the HDCP Key EEPROM. | RO | 0x0 |
| 5 | KEY_EPR_PRGRS | Indicates that HDCP Key EEPROM access is in progress. | RO | 0x0 |
| 4 | KEY_EPR_ACCS_DO | Indicates that HDCP Key EEPROM access is done. | RO | 0x0 |
|  | NE |  |  |  |
| 3 | LOAD_KEY_DONE | Indicates that key-loading procedure is done. | RO | 0x0 |
| 2:1 | RESERVED |  | RO | 0x0 |
| 0 | LOAD_KEY_CNT[8] | Loaded HDCP Key count. | RO | 0x0 |

Device Address: 0x64 Offset Address: 0x80C3

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:6 | RESERVED |  | RO | 0x0 |
| 5 | RX_VSYNC_POL_DET | VSYNC polarity detected by HDCP RX. | RO | 0x0 |
| 4 | RX_HSYNC_POL_DET | HSYNC polarity detected by HDCP RX. | RO | 0x0 |
| 3 | RX_AVMUTE_STATUS | Indicates that HDCP RX is in AVMUTE status. | RO | 0x0 |
| 2 | RX_INVLD_MUTE | Indicates that HDCP RX detected invalid mute events. | RO | 0x0 |
| 1 | RX_BSTATUS_RD_IN D | Clear the flag RX_BSTATUS_RD. | RO | 0x0 |
| 0 | RX_AKSV_RCVD | Indicates that HDCP RX has received AKSV. | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x80D2

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6 | WAKE_CTRL_EN | The status is set to 1 when receive a wakeup control command. | RO | 0x0 |
| 5 | ERROR_FOLLOWER | The status is set to 1 when CEC receive a error bit(start bit error or data bit error). | RO | 0x0 |
| 4 | ERROR_INITIATOR | The status is set to 1 when CEC send a error bit(start bit error or data bit error). | RO | 0x0 |
| 3 | ARB_LOST | The status is set to 1 when CEC device has lost arbitration. | RO | 0x0 |
| 2 | NACK | The status is set to 1 when send message no device ack. | RO | 0x0 |
| 1 | INTR_RX_FINISH | The status is set to 1 when CEC receive data(start bit and data bit) done. | RO | 0x0 |
| 0 | DONE | The status is set to 1 when CEC send data(start bit and data bit) done. | RO | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x80D3

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4:0 | O_RX_BUF_CNT[4:0] | Output rx received data counter. | RO | 0x00 |

Device Address: 0x64

Offset Address: 0x80D4

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA0[7:0] | Received CEC data0. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80D5

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA1[7:0] | Received CEC data1. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80D6

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA2[7:0] | Received CEC data2. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80D7

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA3[7:0] | Received CEC data3. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80D8

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA4[7:0] | Received CEC data4. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80D9

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA5[7:0] | Received CEC data5. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80DA

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA6[7:0] | Received CEC data6. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80DB

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA7[7:0] | Received CEC data7. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80DC

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA8[7:0] | Received CEC data8. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80DD

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA9[7:0] | Received CEC data9. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80DE

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA10[7:0] | Received CEC data10. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80DF

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA11[7:0] | Received CEC data11. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80E0

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA12[7:0] | Received CEC data12. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80E1

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA13[7:0] | Received CEC data13. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80E2

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA14[7:0] | Received CEC data14. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80E3

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_RX_DATA15[7:0] | Received CEC data15. | RO | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80E4

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA0[7:0] | CEC data0 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80E5

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA1[7:0] | CEC data1 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80E6

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA2[7:0] | CEC data2 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80E7

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA3[7:0] | CEC data3 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80E8

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA4[7:0] | CEC data4 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80E9

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA5[7:0] | CEC data5 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80EA

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA6[7:0] | CEC data6 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80EB

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA7[7:0] | CEC data7 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80EC

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA8[7:0] | CEC data8 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80ED

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA9[7:0] | CEC data9 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80EE

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA10[7:0] | CEC data10 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80EF

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA11[7:0] | CEC data11 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80F0

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA12[7:0] | CEC data12 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80F1

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA13[7:0] | CEC data13 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64

Offset Address: 0x80F2

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA14[7:0] | CEC data14 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x80F3

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | CEC_TX_DATA15[7:0] | CEC data15 to be sent. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x80F4

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4:0 | TX_BUF_CNT[4:0] | Tx transmit data counter set. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x80F5

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:1 | RESERVED |  | RO | 0x00 |
| 0 | S_BUFFER_LOCK | Rx receive data buffer lock enable:0: cec data is stored rxdata;1: cec data is not stored rxdata. | RW | 0x0 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x80F6

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | S_WAKE_CTRL_STATUS[7:0] | Wakeup ctrl status soft value. | RW | 0xFF |

Default: 0xFF

Device Address: 0x64 Offset Address: 0x80F7

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | L_ADDR_L[7:0] | Logic address mapping address low byte. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x80F8

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | L_ADDR_H[7:0] | Logic address mapping address high byte. | RW | 0x80 |

Default: 0x80

Device Address: 0x64 Offset Address: 0x80F9

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:5 | RESERVED |  | RO | 0x0 |
| 4 | S_STANDBY | CEC standby mode set. | RW | 0x0 |
| 3 | BC_NACK | No ack broadcast message set. | RW | 0x0 |
| 2:1 | FRAM_TYP[1:0] | Free time setting:00 = 3 data bit;01 = 5 data bit;10 = 7 data bit; | RW | 0x1 |
|  |  | 11 = Reserved. |  |  |
| 0 | S_SEND | Send data start signal. | RW | 0x0 |

Device Address: 0x64 Offset Address: 0x80FA

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6:0 | S_INTR_MSK[6:0] | Interrupt mask signal. | RW | 0x7F |

Default: 0x7F

Device Address: 0x64 Offset Address: 0x80FB

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6:0 | S_INTR_POL[6:0] | Output interrupt polarity. | RW | 0x7F |

Default: 0x7F

Device Address: 0x64 Offset Address: 0x80FC

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7 | RESERVED |  | RO | 0x0 |
| 6:0 | S_INTR_CLR[6:0] | Interrupt clear signal. | RW | 0x00 |

Default: 0x00

Device Address: 0x64 Offset Address: 0x80FD

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:4 | S_DIV_SET[11:8] | CEC clock divider set. | RW | 0x0 |
| 3 | S_FBACK_RX_ERR_CTRL | CEC control CEC line enable when CEC RX receive message error. | RW | 0x1 |
| 2 | S_SEND_RX_ACK_EN | CEC RX receive message enable when CEC TX send message.0 = CEC RX don't receive message when CEC TX send message;1 = CEC RX receive message when CEC TX send message. | RW | 0x1 |
| 1 | S_S2P_SEND_SEL | Send data start control signal select:0 = Start siganl is s_send;1 = Start signal is s_send&amp;rdybsy. | RW | 0x1 |
| 0 | S_FILT_EN | CEC data filter enable. | RW | 0x0 |

Default: 0x0E

Device Address: 0x64 Offset Address: 0x80FE

| Bits | Name | Description | Access | Default |
| --- | --- | --- | --- | --- |
| 7:0 | S_DIV_SET[7:0] | CEC clock divider set. | RW | 0xC3 |

Default: 0xC3