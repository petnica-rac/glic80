# glic80

## How to build and flash glic80 firmware

1. Clone the repository:

	 ```bash
	 git clone https://github.com/petnica-rac/glic80.git
	 cd glic80
	 ```

2. Build the project:
	```bash
	mkdir build
	cd build
	cmake ..
	make
	```

3. Next steps:
   - Connect glic80 board to your computer via USB.
   - Click on "BOOT" button and while holding it, press "RESET" button once, then release "BOOT" button.
   - Mount RP2040-Zero as RPI-RP2 drive.
   - Copy the generated `glic80.uf2` file from `build` folder to RPI-RP2 drive.
   - glic80 board will reboot and start running the new firmware.

## Sending Z80 programs to glic80

Compile glic80_send.c using gcc:

```bash
gcc -o glic80_send glic80_send.c
```

Run the program with the serial port and the file to send as arguments:

```bash
./glic80_send /dev/ttyUSB0 program.bin
```

Replace `/dev/ttyUSB0` with the appropriate serial port for your system and `program.bin` with the path to the Z80 program you want to send.