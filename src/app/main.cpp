#include <iostream>
#include <unistd.h>

#include "app_config.h"
#include "fw_log.hpp"

#include "main_ctrl_server.hpp"



int main(int argc, char *argv[])
{
    int ret = FW_SUCCESS;
    
    do {

        MainCtrlServer mainCtrlServer;
        ret = mainCtrlServer.MainCtrlServerStart();
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Main ctrl server start failed!");
            break;
        }


        while (!mainCtrlServer.GetIsQuite()) {

            sleep(1);
        }

        ret = mainCtrlServer.MainCtrlServerStop();
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Main ctrl server stop failed!");
            break;
        }
        

    } while (0);


    return ret;
}