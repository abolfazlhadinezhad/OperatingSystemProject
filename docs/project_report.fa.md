# گزارش پروژهٔ سیستم‌عامل: سامانهٔ مدیریت هم‌زمان کتابخانه

## چکیده

این پروژه یک سامانهٔ کتابخانهٔ درون‌حافظه‌ای است که یک پروتکل TCP واقعی را روی loopback اجرا می‌کند. فاز اول مفاهیم پردازه، `fork`، IPC شبکه‌ای و مالکیت داده توسط سرویس‌ها را نشان می‌دهد. فاز دوم همان مسئله را با پردازهٔ کتابخانه، پردازهٔ کلاینت، ریسه‌های handler و قفل Readers–Writers حل می‌کند.

## تعریف مسئله و اهداف

چند کاربر باید بتوانند هم‌زمان ثبت‌نام کنند، کتاب ثبت کنند، کتابی را قرض بگیرند و بازگردانند. جدول کاربران و کتاب‌ها باید سازگار بمانند، یک کتاب هم‌زمان به دو نفر داده نشود و اجرای برنامه بدون zombie، نشت socket یا خطای log تمام شود.

## معماری فاز اول

Creator ابتدا Library را با `fork` می‌سازد و از readiness pipe پورت آماده را دریافت می‌کند. Library دو پردازهٔ User Service و Book Service را می‌سازد. هر فایل سناریو یک Client Process دارد. برای هر اتصال، حداکثر سه Handler Process وجود دارد. User و Book Service مالک واقعی جدول‌های خود هستند؛ handlerها از طریق TCP داخلی `auth` و عملیات کتاب را درخواست می‌کنند. این تصمیم مشکل copy-on-write و کپی‌های مستقل پس از `fork` را حل می‌کند.

## معماری فاز دوم

Creator فقط Library و یک Client Process را می‌سازد. Client برای هر فایل یک `std::thread` joinable ایجاد می‌کند. Library جدول‌ها را در همان address space دارد و برای هر درخواست یک handler thread تا ظرفیت تنظیم‌شده ایجاد می‌کند. Users و Books دو قفل مستقل `std::shared_mutex` دارند. ثبت‌نام نویسنده است؛ authentication و availability خواننده‌اند؛ lend و return نویسنده‌اند.

## TCP، log و shutdown

پیام‌ها newline-delimited هستند و helperهای socket partial send/receive، `EINTR`، timeout و سقف ۱۰۲۴ بایت دارند. هر log entry با timestamp میلی‌ثانیه، PID، PPID، TID، phase و component با `flock` نوشته می‌شود. درون پردازه نیز mutex مانع تداخل ریسه‌هاست. signal handler فقط flag تنظیم می‌کند و cleanup در مسیر معمول انجام می‌شود؛ Creator با `waitpid` همهٔ فرزندان را reap می‌کند.

## جلوگیری از race و deadlock

در فاز اول سرویس مالک جدول است. در فاز دوم check و update قرض‌دادن داخل یک exclusive lock انجام می‌شود. authentication قبل از lock کتاب تمام می‌شود و هیچ عملیاتی دو جدول را هم‌زمان قفل نمی‌کند؛ پس circular wait ایجاد نمی‌شود. `shared_mutex` عدالت starvation-free را تضمین نمی‌کند و پروژه چنین ادعایی ندارد.

## آزمایش و نتایج واقعی

در WSL2 با GCC 15.2 و Debug، `ctest` شامل parser unit و integration smoke با نتیجهٔ ۲ از ۲ موفق اجرا شد. integration، readiness، malformed request، duplicate registration و partial TCP را برای هر دو فاز آزمایش کرد. stress ده کلاینتی برای هر دو فاز با کد خروج ۰ و صفر خطای غیرمنتظره اجرا شد؛ تعداد ۳۱ درخواست handler ثبت شد. موفقیت‌های متفاوت در stress ناشی از شکست‌های معتبر business مانند رقابت برای یک کتاب است، نه جعل نتیجه.

## نحوهٔ اجرا

```bash
cmake --preset debug && cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/library_phase1 --scenario-dir scenarios/basic --log-file logs/phase1.log
./build/library_phase2 --scenario-dir scenarios/basic --log-file logs/phase2.log
```

## محدودیت‌ها

PDFهای رسمی فاز اول و دوم در checkout ورودی موجود نبودند و بنابراین تطبیق نمودارهای مدرس تأیید نشده است. تست matrix کامل ۱ تا ۱۰۰ کلاینت، sanitizer و اندازه‌گیری حافظه/CPU در این اجرا انجام نشده‌اند. جزئیات فرض‌ها در `docs/requirements.md` آمده است.

## نتیجه‌گیری

هر دو معماری مستقل، TCP، ثبت‌نام، کتاب، قرض، بازگشت، logging هم‌زمان و shutdown کنترل‌شده را پیاده می‌کنند. تفاوت اصلی در مالکیت حافظه و روش هم‌زمانی است: فاز اول با جداسازی پردازه و IPC، و فاز دوم با حافظهٔ مشترک و Readers–Writers.
