# Final Design
<div align="center">
  <div style="overflow-x: auto; gap: 10px; padding-bottom: 10px; white-space: nowrap; display: inline-block; margin-right: 10px;">
    <img src="https://github.com/rbradleyrau-creator/PulseOximeter/blob/main/Final_Design/Drawings%2BSchematics/PulseOximeter_3D_Topside.png" width="400" height="260" />
    <img src="https://github.com/rbradleyrau-creator/PulseOximeter/blob/main/Final_Design/Drawings%2BSchematics/PulseOximeter_3D_BottomSide.png" width="400" height="260" />
  </div>
  <br>
  
  <details>
    <summary><b>Click here to expand Copper Layers</b></summary>
    <br>
    <img src="https://github.com/rbradleyrau-creator/PulseOximeter/blob/main/Final_Design/Drawings%2BSchematics/PulseOximeter_TopLayer.png" width="100%">
    <hr>
    <img src="https://github.com/rbradleyrau-creator/PulseOximeter/blob/main/Final_Design/Drawings%2BSchematics/PulseOximeter_InLayer1.png" alt="SInner Layer 1" width="100%">
    <hr>
    <img src="https://github.com/rbradleyrau-creator/PulseOximeter/blob/main/Final_Design/Drawings%2BSchematics/PulseOximeter_InLayer2.png" alt="Inner Layer 2" width="100%">
    <hr>
    <img src="https://github.com/rbradleyrau-creator/PulseOximeter/blob/main/Final_Design/Drawings%2BSchematics/PulseOximeter_BottomLayer.png" alt="Bottom Layer" width="100%">
  </details>
</div>

<br>

<img src="https://github.com/rbradleyrau-creator/PulseOximeter/blob/main/Final_Design/Drawings%2BSchematics/High-Level Block Diagram.png" width="500" height="500" align="right"/>

### Project Overview & Features
The final design consists of two major parts:
  - A PCBA containing each critical component
  - A 3D Modeled Enclosure to house the PCBA 

The PCB for the pulse oximeter combines all of the previous features into a singular board, with the STC3115AIQT as an exception. The board consists of an STM32U073KC processor connected to three peripherals: the STC3115AIQT fuel gauge over I2C, the MAX86141 HR/Sp02 sensor over SPI1, and an FFC connector over SPI3 for interfacing with the DT010ATFT LCD display. In addition, the processor is also connected to USB 2.0 and has SWD, boot, and reset access via exposed plated through holes. 

<br clear="right"/>
  Aside from those connections, the board operates on 3.3Vwhich is provided by the LM3676 buck converter. This component is supplied with anywhere from 5.5V (USB) to 3.0V (Battery), all of which are valid voltages for the LM3676 and a large factor for why the part was chosen. The board also includes MCP73831T battery charger which charges the battery whilst the USB is connected. 
  <br><br>
  The enclosure that houses this PCB measures at 3cm wide, 6cm long, and approximately 2cm tall and is designed for 3D printing. It is separated into two pieces that contain four dowels for a secure connection, however, the strength of this connection varies from printer to printer. In addition, the enclosure provides four openings in its casing: one at the bottom for the LED and photodiodes of the sensor, one at the top for the LCD Display, one on the side for the ON/OFF button, and one in the rear for USB port access. 

### Design Process

  The main schematic design of the PCB is largely a combination of the previous three boards into one singular board, however with some exceptions. Firstly, the TPB4056B battery charger was replaced with the MCP73831T. This was due to the fact that the TPB took up significant area on the PCB and was no longer available at the selected PCB manufacturer. A second change was the inclusion of the STC3115AIQT fuel gauge. This part was included in order to better gauge the battery life of the attached 3.7V Li-ion battery, since the discharge curve of Li-ion batteries are largely non-linear. One final design decision was the inclusion of plated through-holes for debugging. The decision was made in order to debug the newly included component and to avoid additional costs incurred due to additional manufacturing. 
  <br><br>
	For layout, the design was based around a centralized STM32 with the external connectors (USB, PH connector, ON/OFF switch, etc) being positioned in a way that made sense with the intended device enclosure. The board stack up was 4 layers with the top and bottom layers acting as signal layers and the internal layers as ground planes (with a few exceptions). One major design challenge that came up in the making of this board was the 3.3V plane that existed on the bottom of the board. Due to the large number of interconnections, this plane was broken up in several areas leading to vias being omitted from the plane or being connected by thin copper polygons. To fix this issue, components were moved to areas where they could source higher current in addition to a bridge through layer 2 to connect two un-connected polygons in the plane.
  <br><br>
	A second challenge in the design came from the placement of the LM3676 buck converter in relation to the USB data lines. Due to the required placement of the PH connector, the buck converter was located in the bottom left corner. To prevent the high-frequency switching from affecting sensitive components,  sensitive ICs like the MAX86141 IC were placed in the opposite corner of the board. However, the data lines of the USB could not be relocated. To minimize the effect this switching would have on these lines, the STM32 was shifted upward to allow the maximum distance between the data lines and the offending trace. This distance ended up being 5 times larger than the trace width of the data lines, providing satisfactory protection for full-speed USB.
  <br><br>
	A third challenge that came up in the design was the routing of SPI. Originally, the board was designed to operate with only one MOSI & MISO. However, this would have required a star connection scheme, resulting in disconnected ends causing reflections and ringing. To remove this factor, tertiary SPI pins on the STM32 were used to set up two separate communications. While this did take up more real estate on the board, it did allow for the display and MAX86141 connections to operate at different clocking frequencies which allowed the refresh rate of the DT010ATFT to quadruple. 

### Testing and Results

The board arrived late October 2026, and entered testing in early December of the same year. One significant problem came up during testing which had to do with noise caused by the buck converter. The issue was that 
the buck converter was interfering with the SPI communication between the STM32 and MAX8614, causing bits to flip in data transfer. This was resolved by lowering the SPI communication speed to 62.5KHz, from 2MHz, which reduced the error rate from 30% to ~0%. If this board were to be redesigned, greater care would be taken to avoid this interference, allowing higher communication speeds to be achieved. This could also be done by swapping the Buck converter to an LDO, at the cost of battery life. On a related note, a redesign would also include a MOSFET connected to the LCD power pin, allowing the backlight to be turned off, increasing battery life.
 <br><br>
	Once testing was completed, the enclosure was printed and the device was assembled. A demonstration is available below for the completed project.
	
<div align="center">
  
   [![Pulse Oximeter Demonstration](https://img.youtube.com/vi/E9MrscqHAng/0.jpg)](https://www.youtube.com/watch?v=E9MrscqHAng)
   
</div>

## Known Issues

This board currently has two known issues: <br>

1. The SPI communication between the MAX86141 sensor and STM32 is highly susceptible to interference from nearby electronics along with the onboard buck converter and battery charger. This issue is due to the logic level mismatch between the two devices (MAX operates on 1.8V logic while the STM32 operates on 3.3V). The problem emerges as highs often being interpreted as lows by the STM32, however, due to variations in STM32 chips, some boards may still work as is the case with the final product. However, future board should include a level converter on the SPI line to prevent significant interference in sensor communication. <br>

2. There is a constant power draw from the LCD display. Power cannot be cut from the display, leading to a constant current draw to the display of approximately 15-20mA. The suggested solution to this problem would be to connect a MOSFET to this trace with the Gate connected to the STM32 for software control.

## List of Major Components/Datasheets

Sensors/Processors <br>
 - [STM32U073KCU6](https://www.st.com/resource/en/datasheet/stm32u073c8.pdf) <br>
 - [HR/Sp02 Sensor - MAX86141](https://www.analog.com/media/en/technical-documentation/data-sheets/max86140-max86141.pdf) <br>
 - [Fuel Gauge -STC3115AIQT](https://www.st.com/content/ccc/resource/technical/document/datasheet/24/05/c6/c7/0c/72/41/39/DM00066800.pdf/files/DM00066800.pdf/jcr:content/translations/en.DM00066800.pdf) <br>

Power 
- [Buck Converter - LM3676](https://www.ti.com/lit/ds/symlink/lm3676.pdf?ts=1784331233319&ref_url=https%253A%252F%252Fwww.ti.com%252Fproduct%252FLM3676) <br>
- [Battery Charger IC - MCP73831](https://www.mouser.com/datasheet/3/282/1/MCP73831_Family_Data_Sheet_DS20001984H.pdf) <br>
- [LDO - LP5907](https://www.ti.com/lit/ds/symlink/lp5907.pdf) <br>

Diodes/MOSFETs
- [Schottky Diode - NSR0620P2](https://www.onsemi.com/pdf/datasheet/nsr0620p2-d.pdf) <br>
- [P-Channel MOSFET - DMG1013T](https://www.diodes.com/datasheet/download/DMG1013T.pdf) <br>
- [ESD Diodes - USBLC6-2SC6Y](https://www.st.com/resource/en/datasheet/usblc6-2sc6y.pdf) <br>
- [LED(s) - SFH 7018B](https://www.mouser.com/datasheet/3/5912/1/SFH_7018B_EN.pdf) <br>
- [Photodiode - SFH 2704](https://www.mouser.com/datasheet/3/5912/1/SFH_2704_EN.pdf) <br>

Connectors
- [USB Connector - 2171790001](https://www.molex.com/en-us/products/part-detail/2171790001?display=pdf&utm_source=M2X&utm_medium=api&utm_campaign=api&utm_id=M2X_API?utm_source=M2X&utm_medium=api&utm_campaign=api&utm_id=M2X_API) <br>
- [13P FFC Connector - 527451397](https://www.molex.com/en-us/products/part-detail-pdf/527451397?display=pdf) <br>
- [Battery Connector - S2B-PH-SM4-TB](https://www.jst-mfg.com/product/pdf/eng/ePH.pdf) <br>
- [ON/OFF Switch - EP11SD1SAPE](https://www.littelfuse.com/assetdocs/littelfuse-ck-pushbutton-ep-series-datasheet?assetguid=1bab3baa-d70e-403b-9074-f0060fd8bd56)<br>

Peripherals
- [LCD Display - DT010ATFT](https://www.mouser.com/datasheet/3/3687/1/DT010ATFT-Rev1_1-Displaytech-Spec.pdf) <br>
- [Battery - 3.7V Li-ion](https://cdn-shop.adafruit.com/product-files/1570/1570datasheet.pdf) <br>

***

### [Return to Project Page](https://github.com/rbradleyrau-creator/PulseOximeter/tree/main) <br>
