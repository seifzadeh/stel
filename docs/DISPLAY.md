# Interface size and display scaling

Stel 0.15.2 uses 100% of its interface design size, twice the size in 0.15.1.
The default phone window is 840 × 630 logical pixels, Settings is 840 × 600,
and the optional call window is 460 × 580. Window sizes can be adjusted.

Application sizing is separate from the monitor's DPI setting. Windows
125%, 150%, 175%, 200%, 250% and 300% scaling still work normally, including
when moving between monitors. Fractional DPI scales are preserved.
Windows fit the current monitor's work area, with space for the taskbar
and title bar. A completely off-screen window is brought back.

Settings keeps Close outside scrolling content and account
Save/Register/Unregister beside the registration status. Each tab scrolls
independently. Scroll within a page to reach fields below the visible area.

`stel_layout_tests` exercises the actual windows at seven display scales:
100%, 125%, 150%, 175%, 200%, 250% and 300%. It checks sizes, visible controls,
keypad input, scrolling, screen bounds and off-screen recovery.

## اندازهٔ رابط

در نسخهٔ ۰.۱۵.۲ اندازهٔ رابط از ۵۰٪ به ۱۰۰٪ رسیده است. اندازهٔ پیش‌فرض
صفحهٔ اصلی ۸۴۰×۶۳۰، تنظیمات ۸۴۰×۶۰۰ و پنجرهٔ تماس ۴۶۰×۵۸۰ است. اگر فضای
نمایش کمتر باشد، برنامه پنجره‌ها را با فضای مانیتور تنظیم می‌کند.

پنجره‌ها همچنان قابل تغییر اندازه‌اند. Close بیرون بخش اسکرول تنظیمات است و
کلیدهای Save/Register/Unregister بالای فرم اکانت قرار دارند. اگر صفحه کوتاه
بود، داخل تب اسکرول کن. اندازهٔ سند فکس همچنان A4 است.

## LCD clock

In Settings → Date & Time, keep **System time (default)** or select **NTP
server**, enter a hostname or IP address, and choose version 4 or 3. Apply to
save the choice and query the server on UDP port 123. Stel refreshes the sample
every ten minutes and displays it in the system's local time zone. If a valid
reply is unavailable, the LCD uses system time and Settings shows the reason.

ساعت LCD از مسیر Settings → Date & Time تنظیم می‌شود. در حالت NTP، آدرس سرور
و نسخهٔ ۳ یا ۴ را وارد کن و Apply را بزن. نتیجه در همان تب نمایش داده می‌شود.
