#ifndef  _MAIN_H_
#define  _MAIN_H_

#pragma pack(push)
#pragma pack(1)

/* 是否开启Debug模式 */
#define DEBUG 0
#if DEBUG
#define Dprintf(fmt, args...) printf(fmt, ##args)
#define Dperror(msg) (perror(msg))
#else
#define Dprintf(fmt, args...)
#define Dperror(msg)
#endif

#define FISAVEDIR   "/media/uos/RAID"  //"/data"//"/tmp"//"/media/uos/RAID"

#define FILENAME_LENGTH  80
#define CAO_WEI_HAO  11 //11 //12
/*心跳、回放、记录命令uiCmdID*/
#define  RM_FORMATE_DISK		32 		
#define	 RM_MODULESTATUS		14 		/*状态查询，8s为周期*/
#define	 RM_FLPBACK				17 		/*文件回放*/
#define	 RM_FLRECORD				9 		/*文件记录*/

#define  HEAD    0x7E7E
#define  TAIL     0xE7E7
#define	 RM_FLNAME_LENGTH	96  
#define	RM_FS_MAX_NAME_LEN     256 
#define	 RM_FIX_PDATA_LEN	 (920+1024)  
#define	 RM_IP_ADDR_LEN	16	

//记录模式下uiCmdRecdCmd可有以下取值：
#define   RM_START_RECORD	   1			
#define   RM_STOP_RECORD	   4 

//回放模式下uiCmdPbackCmd可有以下取值：
#define  RM_START_PBACK      1
#define  RM_STOP_PBACK       4

/*uiLinkType用于指定记录的链路类型，是网络记录还是SRIO记录*/
#define  RAPIDIO_TYPE	       0 
#define  TCP_TYPE			   1//1 
#define  UDP_TYPE     	       2  /*保留*/  

/*playback speed mode*/
#define ORIGIN      11//5 
#define FULL_SPEED  5//11  

#define	RM_MAX_CHAN_NUM		32			/*最大通道个数*/

#define  NET_FRAME_MAX_LEN   (4*1024*1024)//(32*1024) /*网络帧记录数据 最大32k*/
#define  SRIO_FRAME_MAX_LEN  (4*1024*1024) /*SRIO帧记录数据 最大4m*/

#define SEND_FILE_FULL  (5*1024*1024)  /*全速情况发送文件不超过5M*/
typedef unsigned char UINT8;
typedef int INT32;
typedef unsigned int UINT32;
typedef unsigned short UINT16;
typedef unsigned long UINT64;
typedef  long   UINT64_S;



typedef struct tagIp_Info_S
{
    int socket_info;//socket信息
    const char *IP_name;//当前网口名称
  
    UINT32         ipaddr;  //IP地址
    UINT32        port;                //端口号
    UINT32 chan_num;//通道号
}IP_INFO_s;



typedef struct tagRM_CMD_REQ_S   //请求外层包
{
	UINT32 		uiHead;	
	UINT32		uiNum;							
	UINT32		uiLen;			//2048			0x800
	UINT32		uiSrcID;						
	UINT32		uiDstID;						

	UINT32		uiCmdID;						
	UINT32		uiRspFlag;						
	INT32		iComplete;						

	UINT8		ucRsv[64];						
    UINT8		pData[RM_FIX_PDATA_LEN];	
	UINT32		uiCrc;							
	UINT32		uiEnd;	      //
}RM_CMD_REQ_S;

typedef struct tagRM_CMD_RESP_S  //交互时，记录存储模块返回给DSP（或CPU）
{
	UINT32 		uiHead;			//0x7E7E	
	UINT32		uiNum;			
	UINT32		uiLen;			
	UINT32		uiSrcID;			
	UINT32		uiDstID;			
	
	UINT32		uiCmdID;        //					
	UINT32		uiRspFlag;		//
	INT32		iComplete;		//DSP（或CPU）解析，用于定位ssd状态
	
	UINT8		ucRsv[64];						
	UINT8		pData[RM_FIX_PDATA_LEN];		
	UINT32		uiCrc;							
	UINT32		uiEnd;	        //0xE7E7
}RM_CMD_RESP_S;



/*文件记录*/
/*节点信息是存储端用来区分记录节点的重要标识，SRIO和NET记录/回放均需要发送该节点信息*/
typedef struct tagdspNodeInfoT
{
	UINT32        	boxId; 		// 机箱号
	UINT32			slotId; 		// 槽位号 max=10
	UINT32			dspId; 		// dsp（或CPU）号Max=4
	UINT32        	coreId;		// 若为dsp，核号 max=8，CPU核号按照CPU的最大核心数
	UINT32        	srioId; 		// SRIO Device ID，指请求端的ID
	UINT32        	dbinfo;		// SRIO门铃信息，后续收发端的门铃交互填入该信息

}DspNodeInfoT;
typedef struct tagNetNodeInfo
{
    UINT32         ipaddr;  //IP地址
    UINT32        port;                //端口号
}NetNodeInfo;

typedef struct tagRM_RECD_CMD_S
{
	UINT32			uiCmdRecdCmd;			/*文件记录命令：start，stop*/
	UINT32			uiCmdChan;				/*文件记录通道*/		
	UINT8			uiCmdRecdName[RM_FLNAME_LENGTH];	
	UINT32			uiStartTime;								
	DspNodeInfoT 	sRecdDspInfo;				/* 记录数据源DSP（或CPU）端节点信息 */	
    UINT32        	srioOffset;

	UINT32 			uiLinkType;				/* link Type: SRIO, Net_TCP, Net_UDP */
	UINT32  		uiRecdExpectedTick;		/* 记录节拍，用于节拍验证 :单位毫秒*/  
	UINT32 			uiRecdPkgSize;		    /* 记录报大小，单位字节*/
    NetNodeInfo     netSrcInfo;
	UINT8			ucReserve[RM_FIX_PDATA_LEN - RM_FLNAME_LENGTH - sizeof(DspNodeInfoT) - sizeof(NetNodeInfo)- 7*4];			
/*预留*/ //1944 – 96 – 24 - 28 = 1796
}RM_RECD_CMD_S;

typedef struct tagRM_RECD_STATE_S
{
	DspNodeInfoT 	DspRecdNodeInfo;  /*节点信息*/
	UINT64_S      	ullRecdPkgNum;    /*当前记录包序号*/
}RM_RECD_STATE_S;


typedef	struct	tagRM_PBACK_CMD_S
{
	UINT32			uiCmdPbackCmd;			//start，stop
    UINT16			uiSrcChan;			//单记录回放两路修订通道，数据源通道
    UINT16			uiDstChan;			//回放目标通道					
	UINT8			uiCmdPbackFileName[RM_FLNAME_LENGTH];
    UINT32			uiPbackMode;				//全速 、 原样 	
	DspNodeInfoT 	sPbackDspInfo;			/*回放节点信息，要回放到的位置*/
  //  UINT32			uiPlayAddr;				//DSP（或CPU）回放数据基地址。
    UINT32 			uiPbackTimeOffset;   	//如果回访的文件已经停止记录，此offset表示 lasttime 回退100ms数 。如果回访的文件正在记录 ，表示在当前时间 回退 100ms的数量。
	UINT32  		uiLinkType;				/*回放链路类型*/
    UINT32  		uiPbackExpectedTick;		/*回放节拍，用于回放端节拍验证*/
	UINT32			uiPBackFrameCount;       //回放多少帧 就 自动停止 ，0表示不自动停止 	
    UINT32			srioOffset;             //srio addr
    NetNodeInfo     netSrcInfo;
	UINT8			ucReserve [RM_FIX_PDATA_LEN - RM_FLNAME_LENGTH - sizeof(NetNodeInfo) - 13*4];					/*预留*/
}RM_PBACK_CMD_S;

/* 板卡状态结构 */
typedef struct tagRM_CMD_STATUS_S
{
	UINT32  uiAllSize;							/*总容量*/
	UINT32  uiRemainedSize;							/*剩余容量*/
	UINT32  uiRecdPkgSize[RM_MAX_CHAN_NUM];		/*每个通道记录pkg大小*/
	UINT32  uiPbackPkgSize[RM_MAX_CHAN_NUM];	/*每个通道回放pkg大小*/
	UINT32 	 uiPBackTimeOffset[RM_MAX_CHAN_NUM]; /*每个通道回放偏移时间*/
    UINT32  uiRecdTotalTime[RM_MAX_CHAN_NUM];	/*每个通道记录时长*/
	UINT32  uiRmTemperature; 						/*记录模块温度*/
	UINT32	 uiDeviceState;							/*板卡健康状态*/
	UINT32  uiRecdState; 							/*记录模块记录状态信息*/
	UINT32  uiPbackState; 							/*记录模块回放状态信息*/
	
	RM_RECD_STATE_S sRecdPkgNumInfo[8];			/*4通道SRIO，4通道NET  回放填的是回放节点信息与回放包序号*/
} RM_BORD_STATUS_S;

struct STO_CONFIG
{
    UINT32 storageBoxId;
    UINT32 storageSlotId;
    UINT16 dbRec1;
    UINT16 dbRec2;
    UINT16 dbRep1;
    UINT16 dbRep2;
    UINT32 srioAddrRec1;
    UINT32 srioAddrRec2;
    UINT32 srioAddrRep1;
    UINT32 srioAddrRep2;
    UINT32 storageDevId1;
    UINT32 storageDevId2;
    /* data */
};

typedef struct tagFILE_SAVE_S   //记录文件结构体
{
	UINT64     timestamp; //保存时的时间戳				
    RM_RECD_CMD_S   recdata;//记录命令的实际内容	
	
}FILE_SAVE_INFO;

typedef struct tagSAVEFILE_INFO_S   //记录当前通道  文件记录状态 最新的时间 以及文件名字 当前通道是否正在记录 是否正在回放
{
	UINT64     timestamp; //保存当前通道最新的时间戳	
	UINT64     times100tamp; //距离当前通道最新的时间戳往后延100ms	
	UINT64		num_offset;//距离当前通道最新的时间戳往后延100ms  数据帧数          ----数据帧存放在文件的位置,在文件中的偏移量
	UINT64		sum_num_offset;//当前文件的总帧数
	UINT64    local_frame;//当前帧在文件中的位置
    char filename[FILENAME_LENGTH];//当前正在记录的文件名
	char filesave_flag;  //当前是否正在记录 1 正在记录 0 停止记录
	char fileplback_flag;  //当前是否正在回放 1 正在回放 0 停止回放
	char recd_num; //当前记录的通道号 0-10 网口1-11  11-40 SRIO0 -29
}CUSAVE_FILE_INFO;
typedef struct tagPBACKFILE_INFO_S
{
	UINT32        port[RM_MAX_CHAN_NUM];                //端口号
	UINT32        ipaddr[RM_MAX_CHAN_NUM];  //IP地址
	 UINT32			srioOffset[RM_MAX_CHAN_NUM];             //srio addr
	int        DstChan[RM_MAX_CHAN_NUM];//目的srio通道id
	int        rechan[RM_MAX_CHAN_NUM];//目的srio通道id
	char 		  fileplback_flag[RM_MAX_CHAN_NUM];  //当前是否正在回放 1 正在回放 0 停止回放
	char 		 mode[RM_MAX_CHAN_NUM];//回放模式  0 表示SRIO 1 表示TCP网络 2 表示UDP
	DspNodeInfoT 	sPbackDspInfo[RM_MAX_CHAN_NUM];;	

}PBACKFILE_INFO;
typedef struct tagCHAN_INFO_S
{
     char  recd_chan_num;//当前记录的通道0、1对应两个SRIO通道 2、3、4、5对应4个网口通道
    UINT32         ipaddr;  //IP地址
    UINT32        port;                //端口号
    UINT32      reclength;
    UINT16			uiSrioID;
	UINT8       rec_flag;//记录标志
	   
}CHAN_INFO_S;
//开启回放线程、进程传递的参数
typedef	struct	tagNETSRIOTH_PBACK_CMD_S
{
	UINT32			uiCmdPbackCmd;			//start，stop
    UINT16			uiSrcChan;			//单记录回放两路修订通道，数据源通道
    UINT16			uiDstChan;			//回放目标通道					
	UINT8			uiCmdPbackFileName[RM_FLNAME_LENGTH];
    UINT32			uiPbackMode;				//全速 、 原样 	
	DspNodeInfoT 	sPbackDspInfo;			/*回放节点信息，要回放到的位置*/
   // UINT32			uiPlayAddr;				//DSP（或CPU）回放数据基地址。
    UINT32 			uiPbackTimeOffset;   	//如果回访的文件已经停止记录，此offset表示 lasttime 回退100ms数 。如果回访的文件正在记录 ，表示在当前时间 回退 100ms的数量。
	UINT32  		uiLinkType;				/*回放链路类型*/
    UINT32  		uiPbackExpectedTick;		/*回放节拍，用于回放端节拍验证*/
	UINT32			uiPBackFrameCount;       //回放多少帧 就 自动停止 ，0表示不自动停止 	
    UINT32			srioOffset;             //srio addr
    NetNodeInfo     netSrcInfo;
	char            recd_chan_num;//从哪个记录通道拿数据回放
	char            pback_flag;//回放信息索引 数组 标识

	IP_INFO_s*  ipinfo[RM_MAX_CHAN_NUM];
}NETSRIOTH_PBACK;

typedef struct tagNETFILE_RECD_S   //记录文件结构体
{
	UINT64     timestamp; //保存时的时间戳				
    UINT64   length;//保存本帧的长度
     UINT64  endflag;//0x55aa 存储结束
	char     recbuf[NET_FRAME_MAX_LEN];
	 //char   revbuf[4096-16];
}NETFILE_RECD_INFO;

typedef struct tagSRIOFILE_RECD_S   //记录文件结构体
{
	UINT64     timestamp; //保存时的时间戳				
    UINT64   length;//保存本帧的长度
    UINT64  endflag;//0x55aa 存储结束
	char     recbuf[SRIO_FRAME_MAX_LEN];
}SRIOFILE_RECD_INFO;


typedef struct tagINBSRIOMMP_INFO_S
{
	UINT64 rio_base;//outbound 基地址
	UINT64  rio_inbase;//inbound 基地址
	UINT32 ib_size;//inbound 大小
	UINT32 ob_size;//outnbound 大小
	UINT64 loc_addr;//内存映射时的偏移
	UINT32 sriofd;//srio设备句柄
	
	UINT32        	srioId; 		// SRIO Device ID，指请求端的ID
	char *ibmap;//内存映射时的内存首地址
	UINT8       rec_flag;//记录标志
}INBSRIOMMP_INFO;



extern int serverport ;
extern char *serverip;
extern int  RecdCmd ;
extern int Linktype ;
extern CHAN_INFO_S chaninfo[RM_MAX_CHAN_NUM];

#pragma pack(pop)
#endif