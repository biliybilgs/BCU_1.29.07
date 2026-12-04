#include "malloc.h"

//内存管理准备就绪标志
u8 MemInitready;

//内存池数组(4字节对齐)
__align(4) u8 MemBase[MEM_BASE_SIZE];

//内存管理状态表
u16 MemMapBase[MEM_MAP_TABLE_SIZE];	//内部SRAM内存池MAP

//复制内存数据
//*des:目的地址
//*src:源地址
//n:需要复制的内存长度(字节为单位)
void mymemcpy(void *des,void *src,u32 n)
{
	u8 *xdes = des;
	u8 *xsrc = src;
	
	while(n--) 
	{
		*xdes++ = *xsrc++;
	}
}

//写入内存数据
//*s:内存首地址
//c :要设置的值
//count:需要设置的内存大小(字节为单位)
void mymemset(void*s,u8 c,u32 count)
{
	u8 *xs = s;
	
	while(count--) 
	{
		*xs++ = c;
	}
}

//内存管理初始化  
//memx:所属内存块
void my_mem_init(void)
{
	//内存管理状态表清零,u16型数据，因此需要*2
	mymemset(&MemMapBase, 0, MEM_MAP_TABLE_SIZE*2); 
	
	//内存池所有数据清零 
	mymemset(&MemBase, 0, MEM_BASE_SIZE);

	///内存管理准备就绪标志置1	
	MemInitready = 1;											
}

//获取内存使用率
//memx:所属内存块
//返回值:使用率(0~100)
u8 my_mem_perused(void)  
{  
    u32 used=0, i=0;  
	
    for(i=0;i<MEM_MAP_TABLE_SIZE;i++)  
    {  
        if(MemMapBase[i])
		{
			//使用的内存块数量，通过内存状态表来判断
			used++; 		
		}
    }
	
    return (used * 100) / MEM_MAP_TABLE_SIZE;  	//xxx%
} 

//内存分配(内部调用)
//memx:所属内存块
//size:要分配的内存大小(字节)
//返回值:0XFFFFFFFF,代表错误;其他,内存偏移地址 
u32 my_mem_malloc(u32 size)  
{  
    signed long offset=0;  
    u16 nmemb;	//需要的内存块数  
	u16 cmemb=0;//连续空内存块数
    u32 i;  
	
	//判断内存管理是否准备就绪
    if(!MemInitready)		
	{
		//未初始化,先执行初始化
		my_mem_init();			 	
	}	

    if(size==0)
	{
		//不需要分配
		return 0XFFFFFFFF;				
	}
	
	//获取需要分配的连续内存块数 = 字节数 / 内存块大小
    nmemb = size / MEM_BLOCK_SIZE;  
	
    //有余数则多加一个内存块
	if(size % MEM_BLOCK_SIZE)
	{
		nmemb++;  						
	}
	
	//从内存表最后一个开始查找，搜索整个内存控制区 
    for(offset=MEM_MAP_TABLE_SIZE-1;offset>=0;offset--)		 
    {     
		//内存块状态表为0,表示此内存块没有被使用
		if(!MemMapBase[offset])				
		{
			//连续空内存块数计数增加
			cmemb++;	
		}else
		{
			//连续内存块清零
			cmemb=0;	
		}	
		
		//如果找到了连续nmemb个空内存块
		if(cmemb == nmemb)						
		{
            for(i=0;i<nmemb;i++)  					
            {  
				//将内存状态表写入数据,表示内存块非空 
                MemMapBase[offset+i] = nmemb;  	
            } 	
			
			//内存池偏移地址，位置*内存块位置=返回偏移地址
            return (offset * MEM_BLOCK_SIZE);				  
		}
    }  
	
	//未找到符合分配条件的内存块 
    return 0XFFFFFFFF; 
}  

//释放内存(内部调用) 
//memx:所属内存块
//offset:内存地址偏移
//返回值:0,释放成功;1,释放失败;  
u8 my_mem_free(u32 offset)  
{  
	int i;  
	
	//未初始化,先执行初始化
	if(!MemInitready)		
	{
		my_mem_init();
		
		//未初始化 
		return 1;		 
	} 
	
	//偏移位置在内存池内
	if(offset < MEM_BASE_SIZE)					
	{  
		//偏移所在内存块号码 
		int index = offset / MEM_BLOCK_SIZE;
		
		//内存块数量
		int nmemb = MemMapBase[index];			
		
		
		//内存块清零
		for(i=0; i<nmemb; i++)  				
		{  
			//内存管理表清零,表示内存释放
			MemMapBase[index+i]=0;  			
		}
		
		return 0;  
	}else 
	{
		//偏移超区了
		return 2;		
	}
}  

//分配内存(外部调用)
//memx:所属内存块
//size:内存大小(字节)
//返回值:分配到的内存首地址.
void *mymalloc(u32 size)  
{  
	u32 offset;
	
	//得到分配内存的内存池偏移地址
	offset = my_mem_malloc(size);		
	
	if(offset==0XFFFFFFFF)
	{
		return NULL;  
	}else 
	{
		//得到偏移地址的指针
		return (void*)((u32)MemBase + offset);  
	}
}

//释放内存(外部调用) 
//memx:所属内存块
//ptr:内存首地址 
void myfree(void *ptr)  
{  
	u32 offset;
	
	if(ptr==NULL)
	{
		//地址为0
		return;		
	}  
	
	//当前指针-内存池首地址
	offset = (u32)ptr - (u32)MemBase;		
	
	//释放内存 
	my_mem_free(offset);    
}  

//重新分配内存(外部调用)
//memx:所属内存块
//*ptr:旧内存首地址
//size:要分配的内存大小(字节)
//返回值:新分配到的内存首地址.
void *myrealloc(void *ptr,u32 size)  
{  
    u32 offset;  
	
	//得到分配内存的内存池偏移地址
    offset=my_mem_malloc(size); 	
	
    if(offset==0XFFFFFFFF)
	{
		return NULL; 
	}else  
    {  	
		//拷贝旧内存内容到新内存 								   
	    mymemcpy((void*)((u32)MemBase+offset),ptr,size);
		//释放旧内存
        myfree(ptr);  		
		//返回新内存首地址指针
        return (void*)((u32)MemBase+offset);  				
    }  
}
