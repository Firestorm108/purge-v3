# purge-v3
PURGE is a 300W inductively-coupled plasma sterilizer for electronics fabrication. It is the first machine of many in my completely self-built bedroom factory. It takes a lot of inspiration from modern Tesla coil technology, mainly DRSSTCs and HFSSTCs.
The main improvements this machine makes on existing ICP sterilizers is reducing stress on the drive coil through lowering the transition times on each pulse, as well as a ramped pulse configuration.


<img width="2160" height="1051" alt="Assembly_2026-Dec-22_07-06-53AM-000_CustomizedView50367320679" src="https://github.com/user-attachments/assets/e92765d2-65a4-460e-b778-120298d84fc6" />


<h1>High Voltage Safety</h1>

** I do not advise anyone to replicate this and do not take any responsibility if you choose to do so. **

** This is an advanced high voltage project, DO NOT REPLICATE! **

** I am not responsible for any damage caused from irresponsibly playing with high voltage. ** 

# PCBs
<h4>There are three custom PCBs in this build. </h4>
<h2>Motherboard</h2>
<img width="2112" height="1562" alt="image" src="https://github.com/user-attachments/assets/1dc88e49-141e-4736-9865-989e87ef7e0d" />

<h2>Plasma Generator / RF Generator</h2>
<img width="1224" height="1288" alt="image" src="https://github.com/user-attachments/assets/f01dd82c-7a06-4e0d-824c-fcb0f5b01e21" />

<H2>QCW Buck Converter</H2>
<img width="1936" height="1716" alt="image" src="https://github.com/user-attachments/assets/4aa87c01-f282-4ef0-9812-9f31928ec8ef" />

# Schematics
<h4>The schematics to each PCB</h4>
<h2>Motherboard</h2>
<img width="1310" height="929" alt="Screenshot 2026-12-21 at 11 13 26 PM" src="https://github.com/user-attachments/assets/f71df6a1-5592-4edd-92e8-e901369ff43f" />



<h2>Plasma Generator / RF Generator</h2>
<img width="932" height="646" alt="Screenshot 2026-12-21 at 11 13 40 PM" src="https://github.com/user-attachments/assets/36a55174-5ad7-4b33-b014-4833b4d91ad3" />


<h2>QCW Buck Converter</h2>
<img width="532" height="631" alt="Screenshot 2026-12-21 at 11 13 56 PM" src="https://github.com/user-attachments/assets/ec47ccac-3199-41cb-87d6-ac96b776c9bc" />


## Bill of Materials (BOM)

| Item | Price | Link |
| :--- | :---: | :--- |
| **PCBs** | | |
| ICP/RF Generator | $74.20 | JLCPCB |
| QCW Buck Driver | $94.26 | JLCPCB |
| Motherboard | $106.00 | JLCPCB |
| Shipping | $44.00 | — |
| Duty/Taxes | $95.00 | — |
| ST STW48N60M2 MOSFETs (10) | $30.00 | [LCSC](https://www.lcsc.com/product-detail/C145126.html?s_z=s_p_STW48N60M2) |
| **Power** | | |
| 12V 30A Power Supply | $19.00 | [Amazon](https://www.amazon.com/Taormey-Switching-Converter-Transformer-Industrial/dp/B0DP99NVM7) |
| 36V 10A Power Supply | $23.00 | [Amazon](https://www.amazon.com/HPMN-36V-10A-360W-110-220V/dp/B0DQ87D9PT) |
| Fused Inlet | $8.00 | [Amazon](https://www.amazon.com/3Dman-Rocker-Switch-Socket-C14-2pcs/dp/B07RQV2NPN/) |
| AC Cable | $6.00 | [Amazon](https://www.amazon.com/Standard-Electronics-Computer-Printer-Monitor/dp/B09VRLJD7J/) |
| 50V 220uF Capacitors | $5.00 | [AliExpress](https://www.aliexpress.us/item/3256811625053645.html) |
| **Safety** | | |
| E-Stop | $5.00 | [AliExpress](https://www.aliexpress.us/item/3256806882512884.html) |
| Key Switch | $5.00 | [AliExpress](https://www.aliexpress.us/item/3256806654952501.html) |
| **Programming** | | |
| GX12 5P Female | $4.00 | [AliExpress](https://www.aliexpress.us/item/3256808653764920.html) |
| White GX12 to USB Cable | $6.00 | [AliExpress](https://www.aliexpress.us/item/3256809684242929.html) |
| USB-C Breakout (testing) | $2.00 | [AliExpress](https://www.aliexpress.us/item/3256807135231284.html) |
| **Control and Display** | | |
| 4x (3 ea.) 10K Pots | $10.00 | [AliExpress](https://www.aliexpress.us/item/3256805888485322.html) |
| ON-ON 3 Pin Switches | $4.00 | [AliExpress](https://www.aliexpress.us/item/3256808311134721.html) |
| Switch Caps | $3.00 | [AliExpress](https://www.aliexpress.us/item/3256808311134721.html) |
| 5V 14mm LED Indicators (5) | $8.00 | [AliExpress](https://www.aliexpress.us/item/3256803296928910.html) |
| 4x OLED Screens | $50.00 | [AliExpress](https://www.aliexpress.us/item/3256806171080517.html) |
| MOSFET Breakout | $3.00 | [AliExpress](https://www.aliexpress.us/item/3256807636417337.html) |
| 5K Pot | $3.00 | [AliExpress](https://www.aliexpress.us/item/3256805888485322.html) |
| **Connections, Fans, and Heatsinking** | | |
| 2P, 6P, 7P, 8P, 9P, 10P KF141R Terminals | $20.00 | [AliExpress](https://www.aliexpress.us/item/3256805678141309.html) |
| 2P, 7P Lid Terminals | $5.00 | [AliExpress](https://www.aliexpress.us/item/3256812376147138.html) |
| 8G Thermal Paste | $5.00 | [AliExpress](https://www.aliexpress.us/item/3256806708586635.html) |
| 15x15x7 w/ Pad 2PCS | $5.00 | [AliExpress](https://www.aliexpress.us/item/3256805125401431.html) |
| MOSFET Cooler (x2) | $25.00 | [AliExpress](https://www.aliexpress.us/item/3256809168389115.html) |
| 12V Fans (x3) | $7.00 | [AliExpress](https://www.aliexpress.us/item/3256801696789342.html) |
| **Magnetics** | | |
| MS-157060-2 Toroids | $45.00 | [eBay](https://www.ebay.com/itm/387769360480) |
| 14AWG Magnet Wire | $30.00 | [Amazon](https://www.amazon.com/Emtel-14-AWG-Electrical-Transformer/dp/B0BM7NFFP3) |
| 18AWG Magnet Wire | $12.00 | [Amazon](https://www.amazon.com/BNTECHGO-AWG-Magnet-Wire-Transformers/dp/B07GBN9ZXQ/) |
| Copper Tubing | $10.00 | [Amazon](https://www.amazon.com/uxcell-Refrigeration-Tubing-inches-Copper/dp/B07QZVLB82) |
| **Hardware** | | |
| 8x 400mm 4040 Extrusions | $62.00 | [Amazon](https://www.amazon.com/MECCANIXITY-Aluminum-Extrusion-European-Standard/dp/B0FHP5TC7K) |
| 4x 250mm 4040 Extrusions | $22.00 | [Amazon](https://www.amazon.com/MECCANIXITY-Aluminum-Extrusion-European-Standard/dp/B0FHPVCSF6/) |
| Corner Brackets | $30.00 | [Amazon](https://www.amazon.com/4040-Connector-Corner-Reinforcing-20/dp/B0BS6LNVS9/) |
| 2x Sheet Metal | $40.00 | [Amazon](https://www.amazon.com/dp/B0CW98TQRL) |
| Bottom Sheet Metal | $18.00 | [Amazon](https://www.amazon.com/dp/B0FVF9GXVX) |
| M8 Screws | $17.00 | [Amazon](https://www.amazon.com/Mywish-448PCS-Assortment-Stainless-Washers/dp/B0CTJV3ZVM/) |
| **Total** | | |
| **Pre-Tax Total** | **$960.46** | |
| **Tax** | **$100.00** | |
| **Total** | **$1,060.46** | |
