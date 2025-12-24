#ifndef  __CONFIG_TYPEDEF_H_
#define  __CONFIG_TYPEDEF_H_

#define DEBUG_CTL_SAVE              0       //0 ctl 1 save
#define DEBUG_ENTIRE                0       //0 分server处理 1 一个server处理
#define DEBUG_NET_MAIN_FUNC         1       //
#define DEBUG_TEST_MAIN             0       //
#define DEBUG_TCP_MODE              1       //1 新tcp               0 老tcp
#define DEBUG_SERVER_PROMSG         0       //1 只接收              0 promassge
#define DEBUG_SERVER_LISEN_MODE     0       //1 重新创建套接字       0 保持监听套接字
#define DEBUG_HEAD_MODE             1       //1 带源、目的索引的头   0 无索引的头

#define MAX_PORT_NUM                10       //

#define SAVE_RECORD_FILE_PATH       "/run/media/mmcblk0p3/"

#endif