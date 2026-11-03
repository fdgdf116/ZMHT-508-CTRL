# 1. 简述

508机载信息处理器项目主控板嵌入式软件程序工程代码

# 2. 目录结构

├── build 	// 编译目录，存放所有编译产生的中间文件
├── config 	// 配置文件目录，存放程序运行中依赖的配置文件
│   ├── NetConfig
│   └── OtherConfig
├── extlib	// 外部三方库目录，存放没有源码只有静态或动态库文件
│   ├── include
│   └── lib
├── packet	// 打包目录，存放打包后的固件包
│   ├── app	// 存放上一次编译时未打包的所有固件文件内容
│   ├── version.txt	// 固件版本信息文件
│   └── ZMHT202543_VC1118R1018.tar.gz	// 编译打包完后的固件包
├── script	// 脚本文件目录，存放程序运行依赖的脚本文件
│   ├── StartFw.sh
│   └── StopFw.sh
├── src	// 源码目录，所有.c .cpp需要编译的文件目录
│   ├── app	// 应用层程序目录
│   └── common	// 通用接口目录
├── build.sh	// 编译脚本
├── CMakeLists.txt
└── ReadMe.md

# 3. 版本管理

固件版本通过版本管理文件``packet/version.txt``管理，里面存放了当前固件的版本信息，编译时会读取该文件版本信息并将其传递到编译脚本和应用程序

```
FW_Version:ZMHT202543_VC1118R1018
                     |
                 固件版本信息
```

version.txt



程序编译打包完之后，会在固件包内生产同样的``version.txt``文件，记录固件版本、编译时间、git commit和git分支等信息。

```
FW_Version:ZMHT202543_VC1118R1018
Git_Branch:develop_jpf
Git_Commit:e5649ed
Build_date:2025-12-11 09:19:12
```

# 4. 编译命令

当前代码暂不分设备平台

```
./build.sh
```

