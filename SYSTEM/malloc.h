#ifndef _MALLOC_H
#define _MALLOC_H

#include "stm32f10x.h" 

#ifndef NULL
#define NULL 0
#endif

//mem1内存参数设定,mem1完全处于内部SRAM里面
#define MEM_BLOCK_SIZE				8  				//内存块大小为32字节
#define MEM_BASE_SIZE				8 * 1024 		//最大管理内存32k
#define MEM_MAP_TABLE_SIZE 		MEM_BASE_SIZE / MEM_BLOCK_SIZE  //内存表大小

extern u8 MemBase[MEM_BASE_SIZE];

void mymemset(void *s,u8 c,u32 count);	 //设置内存
void mymemcpy(void *des,void *src,u32 n);//复制内存     
void my_mem_init(void);					 //内存管理初始化函数(外/内部调用)
u32 my_mem_malloc(u32 size);		 //内存分配(内部调用)
u8 my_mem_free(u32 offset);		 //内存释放(内部调用)
u8 my_mem_perused(void);				 //获得内存使用率(外/内部调用) 

//用户调用函数
void myfree(void *ptr);  			//内存释放(外部调用)
void *mymalloc(u32 size);			//内存分配(外部调用)
void *myrealloc(void *ptr,u32 size);//重新分配内存(外部调用)
#endif
