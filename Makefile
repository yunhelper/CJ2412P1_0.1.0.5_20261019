Target=can_record_app_cj2412
Source=main.c file_manage.c file_sqlite.c local_bus.c power_detect.c xml_param_config.c temp_rtc_i2c.c time_handle.c ringBuffer.c power_time.c
#export PATH=/opt/gcc-4.4.7-7215-n64-loongson/usr/bin:$PATH

.PHONY : all clean
all:
	mips64el-linux-gcc $(Source) -o $(Target) -static -I /home/pjx/xml/libxml2-2.9.12/install_dir/include/libxml2 -L /home/pjx/xml/libxml2-2.9.12/install_dir/lib -lxml2 -lsqlite3 -lpthread -ldl -lm  
	mips64el-linux-strip can_record_app_cj2412
RM=rm -rf
clean:
	$(RM) $(Target) *.o
