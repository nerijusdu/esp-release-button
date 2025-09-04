init: 
	. $$HOME/esp/esp-idf/export.sh

dev: 
	idf.py build && idf.py -p /dev/ttyUSB0 flash && idf.py -p /dev/ttyUSB0 monitor


