/********************************************************************
	created:	2017/01/10
	created:	10:1:2017   10:27
	filename: 	D:\rd\src_code\F28M35_PRJ\dtu\dtu_arm\source\file_manage.c
	file path:	D:\rd\src_code\F28M35_PRJ\dtu\dtu_arm\source
	file base:	file_manage
	file ext:	c
	author:		
	purpose:	file manage interface
*********************************************************************/
#ifndef _WIN32
#include <unistd.h>
#include <semaphore.h>
#include <dirent.h>
#endif
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "thread.h"
#include "ipcs.h"

#include "file_manage.h"

#define CFG_HEADER_LEN		60

FILE * sys_fopen (const char * path, const char * mode)
{
	return fopen (path, mode);
}

int sys_fclose (FILE * stream)
{
	int ret1=0, ret2;

	if (stream == NULL) {
		return -1;
	}
#ifndef _WIN32
	ret1 = fsync (fileno (stream));
#endif
	ret2 = fclose (stream);

	if (!ret1 && !ret2) {
		return 0;
	}
	else {
		return -1;
	}
}

int sys_mkdir (const char * path, int mode)
{
	int ret=0;
#ifndef _WIN32
	if (path == NULL) {
		return -1;
	}

	/* 目录已经存在，直接返回 */
	if (access (path, 0) == 0) {
		return 0;
	}

	ret = mkdir (path, 0777);
#endif
	return ret;
}

int write_cfg_header (char fbuf [], char * header)
{
	char buf [CFG_HEADER_LEN + 5];
	u_int i, len, header_start;

	len = 0;
	
	for (i = 0; i < CFG_HEADER_LEN; i++) {
		buf [i] = '-';
	}
	buf [i++] = '\r';
	buf [i++] = '\n';
	buf [i++] = 0;
	strcat (fbuf + len, buf);
	len += strlen (buf);

	header_start = (CFG_HEADER_LEN - strlen (header)) >> 1;
	for (i = 0; i < CFG_HEADER_LEN; i++) {
		if ((i >= header_start) && (* header != 0)) {
			buf [i] = * header++;
		}
		else {
			buf [i] = '-';
		}
	}
	buf [i++] = '\r';
	buf [i++] = '\n';
	buf [i++] = 0;
	strcat (fbuf + len, buf);
	len += strlen (buf);

	for (i = 0; i < CFG_HEADER_LEN; i++) {
		buf [i] = '-';
	}
	buf [i++] = '\r';
	buf [i++] = '\n';
	buf [i++] = 0;
	strcat (fbuf + len, buf);
	len += strlen (buf);
	
	return len;
}

int write_cfg_tailer (char fbuf [])
{
	char buf [CFG_HEADER_LEN + 5];
	u_int i, len;
	
	for (i = 0; i < CFG_HEADER_LEN; i++) {
		buf [i] = '-';
	}
	buf [i++] = '\r';
	buf [i++] = '\n';
	buf [i++] = '\r';
	buf [i++] = '\n';
	buf [i++] = 0;
	strcat (fbuf, buf);
	len = strlen (buf);
	
	return len;
}

int write_cfg_comment (char fbuf [], char * comment, int header_tailer /* 1, 2 */)
{
	char buf [CFG_HEADER_LEN * 2 + 8];
	u_int i, len;

	len = 0;

	if (header_tailer == 1) {
		for (i = 0; i < CFG_HEADER_LEN; i++) {
			buf [i] = '-';
		}
		buf [i++] = '\r';
		buf [i++] = '\n';
		buf [i++] = 0;
		strcat (fbuf + len, buf);
		len += strlen (buf);
	}
 
	for (i = 0; (i < CFG_HEADER_LEN * 2) && (* comment != 0); i++) {
		if (i >= 3) {
			buf [i] = * comment++;
		}
		else if (i == 2) {
			buf [i] = ' ';
		}
		else {
			buf [i] = '-';
		}
	}
	buf [i++] = '\r';
	buf [i++] = '\n';
	buf [i++] = 0;
	strcat (fbuf + len, buf);
	len += strlen (buf);

	if (header_tailer == 2) {
		for (i = 0; i < CFG_HEADER_LEN; i++) {
			buf [i] = '-';
		}
		buf [i++] = '\r';
		buf [i++] = '\n';
		buf [i++] = 0;
		strcat (fbuf + len, buf);
		len += strlen (buf);
	}

	return len;
}

int write_item_u32 (char fbuf [], char * item_name, u_int val)
{
	char buf [100];
	u_int len;

	sprintf (buf, "[%s] = [%u]\r\n", item_name, val);
#if 0
	printf ("w %s", buf);
#endif
	strcat (fbuf, buf);
	len = strlen (buf);

	return len;
}

int write_item_u32_hex (char fbuf [], char * item_name, u_int val)
{
	char buf [100];
	u_int len;

	sprintf (buf, "[%s] = [0x%x]\r\n", item_name, val);
#if 0
	printf ("w %s", buf);
#endif
	strcat (fbuf, buf);
	len = strlen (buf);

	return len;
}

int write_item_hex_seq (char fbuf [], char * item_name, unsigned char val [], u_int size)
{
	char buf [100], tmp [10];
	u_int len, i;

	for (i = 0; i < size; i++) {
		if (i == 0) {
			sprintf (buf, "[%s] = [0x%02x", item_name, val [i]);
		}
		else {
			sprintf (tmp, ":0x%02x", val [i]);
			strcat (buf, tmp);
		}
	}
	strcat (buf, "]\r\n");
#if 0
	printf ("w %s", buf);
#endif
	strcat (fbuf, buf);
	len = strlen (buf);

	return len;
}

int write_item_f32 (char fbuf [], char * item_name, float val)
{
	char buf [100];
	u_int len;

	sprintf (buf, "[%s] = [%f]\r\n", item_name, val);
#if 0
	printf ("w %s", buf);
#endif
	strcat (fbuf, buf);
	len = strlen (buf);

	return len;
}

int get_key_val_str (char fbuf [], char * key, char * val_buf, int buf_len)
{
	char * str, key_buf [100];
	int i;

	sprintf (key_buf, "[%s]", key);
	str = strstr (fbuf, key_buf);
	if (str != NULL) {
		str++; /* skip first '[' */
		while (* str++ != '[');
		for (i = 0; (i < buf_len - 1) && (* str != ']'); i++) {
			val_buf [i] = *str++;
		}
		val_buf [i] = 0;
		return 0;
	}
	else {
		return -1;
	}
}

int get_key_pos (char fbuf [], char * key)
{
	char * str;

	str = strstr (fbuf, key);

	if (str == NULL) {
		return -1;
	}
	else {
		return (int)str - (int)fbuf;
	}
}

int read_item_u32 (char fbuf [], char * key, u_int * val)
{
	char str_val [20];

	if (get_key_val_str (fbuf, key, str_val, sizeof (str_val)) != 0) {
		return -1;
	}

	* val = strtoul (str_val, NULL, 10);
#if 0
	printf ("r [%s] = [%u]\r\n", key, * val);
#endif
	return 0;
}

int read_item_u32_hex (char fbuf [], char * key, u_int * val)
{
	char str_val [20];

	if (get_key_val_str (fbuf, key, str_val, sizeof (str_val)) != 0) {
		return -1;
	}

	* val = strtoul (str_val, NULL, 0x10);
#if 0
	printf ("r [%s] = [0x%x]\r\n", key, * val);
#endif
	return 0;
}

int read_item_hex_seq (char fbuf [], char * key, unsigned char val [], u_int * size)
{
	char str_val [40], * str, seps [] = ":";
	int i;

	if (get_key_val_str (fbuf, key, str_val, sizeof (str_val)) != 0) {
		return -1;
	}

	str = strtok (str_val, seps);
	i = 0;
	while (str != NULL) {
		val [i++] = strtoul (str, NULL, 0x10);
		str = strtok (NULL, seps);
	}
	* size = i;
#if 0
	printf ("r [%s] = [0x%02x", key, val [0]);
	for (i = 1; i < * size; i++) {
		printf (":0x%02x", val [i]);
	}
	printf ("]\r\n");
#endif
	return 0;
}

int read_item_f32 (char fbuf [], char * key, float * val)
{
	char str_val [20];

	if (get_key_val_str (fbuf, key, str_val, sizeof (str_val)) != 0) {
		return -1;
	}

	* val = atof (str_val);
#if 0
	printf ("r [%s] = [%f]\r\n", key, * val);
#endif
	return 0;
}

int get_file (FILE * fp, char fbuf [])
{
	int len;
	u_int bytes_read;

	fseek (fp, 0, SEEK_END);  
	len = ftell (fp);
	rewind (fp);

	bytes_read = FREAD (fbuf, len, 1, fp);
	if (len != bytes_read) {
		len = -1;
	}
	else {
		fbuf [len] = 0;
	}

	return len;
}

void scan_dir (char * dir, int depth)   // 定义目录扫描函数
{
#ifndef _WIN32
	DIR * dp;                      // 定义子目录流指针
	struct dirent *entry;         // 定义dirent结构指针保存后续目录
	struct stat statbuf;          // 定义statbuf结构保存文件属性
	
	if ((dp = opendir (dir)) == NULL) { // 打开目录，获取子目录流指针，判断操作是否成功
		puts ("can't open dir.");
		return;  
	}

	chdir (dir);                     // 切换到当前目录  

	while ((entry = readdir (dp)) != NULL) { // 获取下一级目录信息，如果未否则循环
		lstat (entry->d_name, &statbuf); // 获取下一级成员属性
		if (S_ISDIR(statbuf.st_mode)) {    // 判断下一级成员是否是目录
			if ((strcmp (".", entry->d_name) == 0) || 
				(strcmp ("..", entry->d_name) == 0)) {
				continue;
			}
			printf ("%*s%s/\n", depth, "", entry->d_name);  // 输出目录名称
			scan_dir (entry->d_name, depth + 4);              // 递归调用自身，扫描下一级目录的内容
		}
		else {
			printf("%*s%s    %d    %s\n", depth, "", entry->d_name, (int)statbuf.st_size, ctime (&statbuf.st_mtim.tv_sec));  // 输出属性不是目录的成员
		}
	}
	chdir ("..");                                                  // 回到上级目录
	closedir (dp);                                                 // 关闭子目录流
#endif
}

/*得到一个文件的长度*/
int get_file_len (FILE * fp, char * file_name)
{
#ifdef _WIN32
	int	len = -1, open_file = 0;

	if (fp == NULL) {
		fp = sys_fopen (file_name, "r");
		open_file = 1;
	}
	if (fp != NULL) {
		fseek (fp, 0, SEEK_END);  
		len = ftell (fp);
		rewind (fp);
	}
	if (open_file) {
		sys_fclose (fp);
	}
#else
	int len = -1;
	struct stat statbuf;

	if (fp != NULL) {
		if (fstat (fileno (fp), &statbuf) == 0) {
			len = (int)statbuf.st_size;
		}
	}
	else if (file_name != NULL) {
		if (lstat (file_name, &statbuf) == 0) {
			len = (int)statbuf.st_size;
		}
	}
#endif

	return len;
}

int recover_file_from_bak (const char * path, const char * path_bak)
{
#ifndef _WIN32
	char cmd_buf [128];

	/* 测试备份文件是否存在 */
	if (access (path_bak, 0) != 0) {
		return -1;
	}

	/* 删除原文件 */
	unlink (path);

	/* 拷贝 */
	sprintf (cmd_buf, "cp %s %s", path_bak, path);
	system (cmd_buf);

	/* 同步 */
	system ("sync");
#endif
	return 0;
}
