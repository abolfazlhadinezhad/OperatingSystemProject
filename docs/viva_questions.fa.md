# پرسش‌های دفاع و پاسخ کوتاه

۱. **پردازه چیست؟** نمونهٔ در حال اجرای برنامه با address space مستقل است.
۲. **ریسه چیست؟** مسیر اجرای سبک داخل یک پردازه با حافظهٔ مشترک همان پردازه است.
۳. **تفاوت Process و Thread؟** پردازه isolation بیشتر و هزینهٔ بیشتر دارد؛ ریسه حافظه را به اشتراک می‌گذارد.
۴. **چرا fork؟** برای نمایش ساختار واقعی پردازهٔ Creator، Library، service و client.
۵. **مقدار بازگشتی fork؟** در parent، PID فرزند؛ در child صفر؛ در خطا منفی یک.
۶. **waitpid چرا؟** برای reap و جلوگیری از zombie.
۷. **Zombie چیست؟** فرزند تمام‌شده‌ای که رکورد status آن هنوز reap نشده است.
۸. **Orphan چیست؟** فرزندی که parent آن زودتر تمام شده؛ `PDEATHSIG` ریسک این پروژه را کم می‌کند.
۹. **Copy-on-Write؟** صفحات حافظه پس از fork تا زمان نوشتن مشترک فیزیکی می‌مانند و سپس کپی می‌شوند.
۱۰. **IPC چیست؟** راه ارتباط پردازه‌ها؛ این پروژه pipe و TCP دارد.
۱۱. **Socket چیست؟** endpoint ارتباطی فایل‌مانند برای TCP.
۱۲. **bind چه می‌کند؟** socket را به آدرس و پورت محلی متصل می‌کند.
۱۳. **listen؟** socket را به حالت پذیرش اتصال می‌برد.
۱۴. **accept و connect؟** اولی اتصال ورودی را تحویل می‌گیرد؛ دومی اتصال خروجی برقرار می‌کند.
۱۵. **چرا recv کامل پیام را تضمین نمی‌کند؟** TCP stream است و مرز send را حفظ نمی‌کند؛ newline framing لازم است.
۱۶. **چرا loopback؟** ارتباط محلی و قابل تکرار بدون وابستگی شبکهٔ بیرونی.
۱۷. **Phase 1 serviceها؟** مالک authoritative جدول هستند و handlerها از TCP استفاده می‌کنند.
۱۸. **Phase 2 serviceها کجا رفتند؟** جدول‌ها مستقیم در Library Process قرار گرفتند.
۱۹. **Critical Section؟** بخشی که دسترسی هم‌زمان به state حساس در آن محدود است.
۲۰. **Race Condition؟** نتیجه به ترتیب زمان‌بندی وابسته و ممکن است نادرست شود.
۲۱. **چرا lend اتمیک است؟** availability check و borrower update زیر یک exclusive lock هستند.
۲۲. **Mutex چیست؟** قفل mutual exclusion برای یک مالک در هر لحظه.
۲۳. **shared_mutex چیست؟** چند reader یا یک writer را اجازه می‌دهد.
۲۴. **Shared lock؟** خواندن هم‌زمان بدون تغییر state.
۲۵. **Exclusive lock؟** نویسندهٔ تنها برای تغییر state.
۲۶. **Readers–Writers؟** تعادل دسترسی هم‌زمان خوانندگان و انحصار نویسندگان.
۲۷. **آیا starvation تضمین نشده؟** بله؛ fairness به implementation `shared_mutex` وابسته است.
۲۸. **چگونه deadlock را کم کردیم؟** هیچ handler دو table lock را nested نمی‌کند.
۲۹. **چرا mutex معمولی برای log بین پردازه‌ها کافی نیست؟** حافظهٔ mutex بین address spaceها یکی نیست.
۳۰. **flock چه می‌کند؟** دسترسی انحصاری به فایل log را بین پردازه‌ها هماهنگ می‌کند.
۳۱. **Partial send؟** helper با offset تا ارسال کل line تکرار می‌کند.
۳۲. **Partial receive؟** helper تا newline می‌خواند و سقف ۱۰۲۴ دارد.
۳۳. **SIGPIPE؟** نادیده گرفته شده و send از `MSG_NOSIGNAL` استفاده می‌کند.
۳۴. **readiness pipe چرا؟** client قبل از bind/listen به سرور حمله نمی‌کند.
۳۵. **سه handler؟** ظرفیت پیش‌فرض مطابق requirement فاز اول است؛ backlog درخواست بعدی را نگه می‌دارد.
۳۶. **client identity؟** stem نام فایل سناریو است.
۳۷. **Register چه برمی‌گرداند؟** `success <id>` و client همان ID را نگه می‌دارد.
۳۸. **duplicate user؟** failure.
۳۹. **duplicate book؟** failure.
۴۰. **بدون register lend؟** ID نامعتبر است و failure می‌شود.
۴۱. **return کاربر دیگر؟** borrower check failure می‌دهد.
۴۲. **book available invariant؟** available یعنی borrower خالی است.
۴۳. **چرا register book auth نمی‌خواهد؟** policy مستند پروژه است.
۴۴. **Sleep اعشاری؟** با `stod` و `std::chrono` اجرا می‌شود.
۴۵. **Malformed command؟** log error می‌شود و simulation ادامه می‌یابد.
۴۶. **thread join چرا؟** برای lifetime قطعی و cleanup قبل از خروج.
۴۷. **Client Process فاز ۲؟** یک پردازه که برای هر فایل یک client thread دارد.
۴۸. **Library handler thread؟** اتصال را می‌خواند، execute می‌کند و response می‌فرستد.
۴۹. **log entry چه دارد؟** timestamp، phase، PID، PPID، TID، component و نتیجه.
۵۰. **چگونه zombie را می‌بینیم؟** `ps` یا `pstree`؛ پروژه با waitpid آن را حذف می‌کند.
۵۱. **چگونه socket را می‌بینیم؟** `ss -ltnp`.
۵۲. **چگونه syscall را می‌بینیم؟** `strace -f -e trace=process,network,file`.
۵۳. **چرا RAII؟** exception و return مسیر cleanup را فراموش نمی‌کنند.
۵۴. **اگر service بمیرد؟** handler خطای TCP می‌گیرد و Creator خطای shutdown را گزارش می‌کند.
۵۵. **آیا Phase 2 الزاماً سریع‌تر است؟** خیر؛ باید workload قابل‌مقایسه اندازه‌گیری شود.
