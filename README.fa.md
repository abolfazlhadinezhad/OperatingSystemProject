# سامانهٔ هم‌زمان مدیریت کتابخانه

این پروژهٔ پایان‌ترم سیستم‌عامل با C++17، دو پیاده‌سازی مستقل از یک سامانهٔ کتابخانه ارائه می‌کند. فاز اول از `fork`، پردازه‌های سرویس، handlerهای فرایندی و TCP داخلی استفاده می‌کند. فاز دوم همان جداسازی پردازهٔ کتابخانه و پردازهٔ کلاینت را نگه می‌دارد، اما کلاینت‌ها و handlerها را به ریسه تبدیل می‌کند و جدول کاربران و کتاب‌ها را با Readers–Writers lock محافظت می‌کند.

## نصب و ساخت

در Ubuntu یا WSL2 اجرا کنید:

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build git python3
cmake --preset debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

اجرای فازها:

```bash
./build/library_phase1 --scenario-dir scenarios/basic --log-file logs/phase1.log
./build/library_phase2 --scenario-dir scenarios/basic --log-file logs/phase2.log
python3 tests/stress.py --build-dir build --clients 10
```

گزینه‌های مهم `--scenario-dir`، `--log-file`، `--port`، `--verbose` و `--handlers` هستند. پورت صفر به سیستم اجازه می‌دهد پورت آزاد انتخاب کند. برای بررسی زندهٔ سرور می‌توان از `--server-only --ready-file /tmp/library.ready` استفاده کرد.

## فایل سناریو

نام فایل، نام کاربر است و هر خط یکی از `Register`، `Register_book Book_Title`، `Lend Book_Title`، `Return Book_Title` یا `Sleep 0.25` است. خطوط خالی و توضیحات با `#` نادیده گرفته می‌شوند. ثبت کتاب نیاز به ثبت کاربر ندارد. شناسهٔ کاربر پس از Register در همان client نگه‌داری می‌شود. ثبت تکراری کاربر یا کتاب شکست محسوب می‌شود و در Return، فقط مالک فعلی کتاب می‌تواند آن را پس بدهد.

## مشاهدهٔ مفاهیم سیستم‌عامل

برای دیدن فرایندها از `pstree -p` و `ps -eLf` و برای دیدن socket از `ss -ltnp` استفاده کنید. فایل‌های `logs/phase1.log` و `logs/phase2.log`، PID، PPID، TID، ایجاد handler، قفل خواندن/نوشتن و نتیجهٔ هر درخواست را ثبت می‌کنند. مستندات تفصیلی در `docs/`، گزارش فارسی در `docs/project_report.fa.md` و راهنمای دفاع در `docs/presentation_guide.fa.md` قرار دارد.

## نکتهٔ مشخصات

دو PDF مشخصات مدرس در checkout اولیه وجود نداشتند؛ این موضوع و فرض‌های قابل‌تغییر در `docs/requirements.md` ثبت شده است. پس از دریافت PDFها، نمودارهای مدرس باید با مستندات تطبیق داده شوند.
