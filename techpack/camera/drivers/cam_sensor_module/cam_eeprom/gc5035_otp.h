/* Copyright (c) 2011-2018, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef GC5035_OTP_H
#define GC5035_OTP_H

#define SENSOR_OTP_CONTROL_REGISTER				 0x0A00
#define SENSOR_OTP_ERROR_FLAG_REGISTER			 0x6f
#define SENSOR_OTP_PAGE_SELECT_REGISTER			 0xfe
#define SENSOR_OTP_BANK_SELECT_REGISTER			 0x0200
#define SENSOR_OTP_PAGE_START_REGISTER			 0x0200
#define SENSOR_OTP_PAGE_END_REGISTER	    	 0x02ff
#define SENSOR_OTP_TOTAL_PAGE_COUNT				 0x0040
#define SENSOR_OTP_PAGE_SIZE					 0x0040
#define SENSOR_OTP_MODULE_ID_OFFSET				 0x0080
//#define SENSOR_OTP_MODULE_ID_SIZE				 0x0010
#define SENSOR_OTP_SENSOR_ID_OFFSET				 0x0090
//#define SENSOR_OTP_SENSOR_ID_SIZE				 0x0010
#define SENSOR_OTP_SENSOR_MODULE_FW_OFFSET		 0x0010
#define SENSOR_MACRO_OTP_SENSOR_MODULE_FW_OFFSET 0x000E
#define SENSOR_FRONT_OTP_SENSOR_MODULE_FW_OFFSET 0x000E
/*============== Load setfile =====================*/
static struct cam_sensor_i2c_reg_array load_sensor_otp_setfile_reg[] = {
	/* Apply System Settings */

	{0xfc, 0x01},
	{0xf4, 0x40},
	{0xf5, 0xe9},
	{0xf6, 0x14},
	{0xf8, 0x49},
	{0xf9, 0x82},
	{0xfa, 0x00},
	{0xfc, 0x81},
	{0xfe, 0x00},
	{0x36, 0x01},
	{0xd3, 0x87},
	{0x36, 0x00},
	{0x33, 0x00},
	{0xfe, 0x03},
	{0x01, 0xe7},
	{0xf7, 0x01},
	{0xfc, 0x8f},
	{0xfc, 0x8f},
	{0xfc, 0x8e},
	{0xfe, 0x00},
	{0xee, 0x30},
	{0x87, 0x18},
	{0xfe, 0x01},
	{0x8c, 0x90},
	{0xfe, 0x00},
};

static struct cam_sensor_i2c_reg_array init_write_sensor_otp_reg[] = {
	{0xfa, 0x10},
	{0xfe, 0x02},
	{0x67, 0xc3},
	{0x59, 0x3f},
	{0x61, 0x02},
	{0x62, 0x00},
	{0x63, 0x30},
	{0x64, 0x00},
	{0x65, 0x05},
	{0x55, 0xb0},
	{0x56, 0xb0},
	{0x57, 0xc8},
	{0x58, 0x88},
	{0x5b, 0x83},
	{0x5c, 0x33},
	{0x66, 0x13},
};

static struct cam_sensor_i2c_reg_array finish_write_sensor_otp_reg[] = {

};

static struct cam_sensor_i2c_reg_array init_read_sensor_otp_reg[] = {
	{0xfa, 0x10},
	{0xf5, 0xe9},
	{0xfe, 0x02},
	{0x67, 0xc0},
	{0x59, 0x3f},
	{0x55, 0x80},
	{0x65, 0x80},
	{0x66, 0x03},
};

static struct cam_sensor_i2c_reg_array finish_read_sensor_otp_reg[] = {

};

#endif /* GC5035_OTP_H */
