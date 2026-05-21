unsigned char step = 1;
UpgradeInfo_t updateInfo = {0};

unsigned int size = 2048;
unsigned int offset = 0;

unsigned char data[2048] = {0};

// ⭐ MOD：新增 CRC变量（用于最终校验）
uint32_t crc_calc = 0;

publish_ota_request();

while(1)
{
    switch(step)
    {
        /************************************************************
         * STEP 1：等待OTA升级信息
         ************************************************************/
        case 1:
        {
            int ret = listen_OTA_task(updateInfo.filename,
                                      updateInfo.filelength,
                                      size,
                                      offset,
                                      data);

            if(ret != 0)
                break;

            updateInfo = drv_read_upgrade_infor();

            offset = 0;   // ⭐ MOD：防止旧数据残留
            size = 2048;

            step = 2;
            break;
        }

        /************************************************************
         * STEP 2：请求下载数据
         ************************************************************/
        case 2:
        {
            publish_ota_download_request(updateInfo.filename,
                                         size,
                                         offset);

            step = 3;
            break;
        }

        /************************************************************
         * STEP 3：接收并写入 Backup区
         ************************************************************/
        case 3:
        {
            int ret = listen_OTA_task(updateInfo.filename,
                                      updateInfo.filelength,
                                      size,
                                      offset,
                                      data);

            if(ret != 0)
                break;

            // ⭐ MOD：写入Backup区
            if(bsp_flash_write(USER_BACKUP_ADDRESS + offset,
                               data,
                               size) != 0)
            {
                printf("Flash write error!\r\n");
                step = 1;
                break;
            }

            memset(data, 0, size);

            offset += size;

            publish_ota_progress(offset * 100 / updateInfo.filelength);

            size = updateInfo.filelength - offset;
            if(size > 2048) size = 2048;

            // ⭐ MOD：下载未完成继续Step2
            if(offset != updateInfo.filelength)
            {
                step = 2;
            }
            else
            {
                step = 4;   // ⭐ 下载完成
            }

            break;
        }

        /************************************************************
         * STEP 4：下载完成标志
         ************************************************************/
        case 4:
        {
            printf("OTA Download Finished!\r\n");

            // ⭐ MOD：写升级状态
            drv_save_update(1);   // 1 = 已下载完成未验证

            step = 5;
            break;
        }

        /************************************************************
         * STEP 5：CRC校验 Backup
         ************************************************************/
        case 5:
        {
            printf("CRC Checking...\r\n");

            // ⭐ MOD：计算Backup区CRC
            crc_calc = calc_crc32(USER_BACKUP_ADDRESS,
                                  updateInfo.filelength);

            if(crc_calc != updateInfo.crc32)
            {
                printf("CRC ERROR!\r\n");

                drv_save_update(0);  // ⭐ MOD：失败标志

                step = 1;  // 重新下载
                break;
            }

            printf("CRC OK!\r\n");

            step = 6;
            break;
        }

        /************************************************************
         * STEP 6：Backup → Application
         ************************************************************/
        case 6:
        {
            printf("Erasing Application...\r\n");

            // ⭐ MOD：擦除App区
            bsp_flash_erase(USER_APPLICATION_ADDRESS,
                            (USER_BACKUP_ADDRESS - USER_APPLICATION_ADDRESS)
                            / FLASH_PAGE_SIZE);

            printf("Copy Backup -> App...\r\n");

            // ⭐ MOD：搬运数据
            for(uint32_t i = 0; i < updateInfo.filelength; i += 2048)
            {
                uint8_t buf[2048];

                bsp_flash_read(USER_BACKUP_ADDRESS + i,
                               buf,
                               2048);

                bsp_flash_write(USER_APPLICATION_ADDRESS + i,
                                buf,
                                2048);
            }

            printf("Copy Done!\r\n");

            drv_save_update(0); // ⭐ MOD：清除升级标志

            step = 7;
            break;
        }

        /************************************************************
         * STEP 7：跳转App
         ************************************************************/
        case 7:
        {
            printf("Jump to Application...\r\n");

            BootJump((uint32_t*)USER_APPLICATION_ADDRESS);

            // ⭐ MOD：防止跳转失败死循环
            while(1);
        }

        default:
            break;
    }
}