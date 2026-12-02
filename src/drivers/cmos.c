// cmos.c
#include "cmos.h"
#include "x86/io.h"  // inb/outb

static uint8_t cmos_read(uint8_t reg) {
    outb(0x70, reg);
    return inb(0x71);
}

// Convert binary-coded decimal (BCD) to a binary integer.
// High four bits: tens digit. Low four bits: ones digit.
static uint8_t bcd_to_bin(uint8_t val) {
    return (val & 0x0F) + ((val >> 4) * 10);
}

// Read the current time into struct RTC.
void cmos_read_rtc(struct RTC* rtc) {
    rtc->second = bcd_to_bin(cmos_read(0x00));  // Seconds
    rtc->minute = bcd_to_bin(cmos_read(0x02));  // Minutes
    rtc->hour   = bcd_to_bin(cmos_read(0x04));  // Hours
    rtc->day    = bcd_to_bin(cmos_read(0x07));  // Day
    rtc->month  = bcd_to_bin(cmos_read(0x08));  // Month
    rtc->year   = bcd_to_bin(cmos_read(0x09));  // Last two digits of the year
    rtc->century = bcd_to_bin(cmos_read(0x32)); // First two digits of the year
}

// Read the RTC data from CMOS and format it as a string.
void format_date_time(char* buf) {
    struct RTC rtc;

    // Read the date and time from CMOS.
    cmos_read_rtc(&rtc);

    // Format as "YYYY/MM/DD HH:MM:SS".
    buf[0]  = '0' + (rtc.century / 10);
    buf[1]  = '0' + (rtc.century % 10);
    buf[2]  = '0' + (rtc.year / 10);
    buf[3]  = '0' + (rtc.year % 10);
    buf[4]  = '/';
    buf[5]  = '0' + (rtc.month / 10);
    buf[6]  = '0' + (rtc.month % 10);
    buf[7]  = '/';
    buf[8]  = '0' + (rtc.day / 10);
    buf[9]  = '0' + (rtc.day % 10);
    buf[10] = ' ';
    buf[11] = '0' + (rtc.hour / 10);
    buf[12] = '0' + (rtc.hour % 10);
    buf[13] = ':';
    buf[14] = '0' + (rtc.minute / 10);
    buf[15] = '0' + (rtc.minute % 10);
    buf[16] = ':';
    buf[17] = '0' + (rtc.second / 10);
    buf[18] = '0' + (rtc.second % 10);
    buf[19] = '\0';
}
