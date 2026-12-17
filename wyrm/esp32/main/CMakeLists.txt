idf_component_register(SRCS "wspk_chip2.c" "link_spi.c" "link_uart.c" INCLUDE_DIRS "." REQUIRES wyrmspeak esp_driver_i2s esp_driver_spi esp_driver_uart esp_driver_gpio fatfs esp_partition)
# component names valid on ESP-IDF 5.3+ and 6.x (IDF 6 no longer has the old all-in-one "driver")
# The English voice data (made by mkdata.sh into ../data) becomes the read-only "wspkdata" FAT partition.
fatfs_create_rawflash_image(wspkdata ${CMAKE_CURRENT_LIST_DIR}/../data FLASH_IN_PROJECT PRESERVE_TIME)
