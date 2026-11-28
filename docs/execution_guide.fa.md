# راهنمای نصب و اجرا در Windows، WSL2 و VS Code

## نصب WSL2

PowerShell را با دسترسی Administrator باز کنید و در صورت نصب نبودن WSL اجرا کنید:

```powershell
wsl --install -d Ubuntu
wsl --update
wsl --list --verbose
```

پس از restart، Ubuntu را از Start Menu باز کنید و نام کاربری و گذرواژهٔ لینوکس را بسازید. برای ورود بعدی از PowerShell می‌توان `wsl -d Ubuntu` را اجرا کرد.

## دریافت پروژه و ابزارها

در ترمینال Ubuntu:

```bash
cd /mnt/e/PROJECTS/OperatingSystemProject
git clone <repository-url> OperatingSystemProject
cd OperatingSystemProject
sudo apt update
sudo apt install -y build-essential cmake ninja-build git python3
```

اگر repository از قبل روی Windows وجود دارد، مسیر درایو C در WSL معمولاً `/mnt/c/` و درایوهای D و E به‌ترتیب `/mnt/d/` و `/mnt/e/` هستند. مسیر را متناسب با محل واقعی پروژه انتخاب کنید. فایل‌ها در filesystem لینوکس WSL معمولاً برای build سریع‌ترند؛ مسیر mounted Windows دسترسی مستقیم از Windows را ساده می‌کند.

## VS Code با WSL

VS Code و افزونهٔ WSL را در Windows نصب کنید. از Ubuntu وارد پوشهٔ پروژه شوید و `code .` را اجرا کنید. پنجره باید به WSL متصل شود؛ compiler و CMake kit را نسخهٔ Linux انتخاب کنید، نه compiler ویندوز.

## ساخت، تست و اجرا

از ریشهٔ repository در Ubuntu:

```bash
cmake --preset debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/library_phase1 --scenario-dir scenarios/basic --log-file logs/phase1.log
./build/library_phase2 --scenario-dir scenarios/basic --log-file logs/phase2.log
python3 tests/stress.py --build-dir build --clients 10
```

هر فایل `.txt` یک کاربر است؛ برای نمونه `alice.txt` می‌تواند شامل `Register`، `Register_book Operating_Systems`، `Lend Operating_Systems`، `Sleep 0.25` و `Return Operating_Systems` باشد. راهنمای grammar در `README.fa.md` آمده است.

## مشاهدهٔ پردازه، ریسه و log

برای مشاهدهٔ درخت پردازه‌ها `pstree -p`، برای مشاهدهٔ LWPها `ps -eLf` و برای socketهای TCP `ss -ltnp` را اجرا کنید. رویدادهای واقعی هر اجرا در log مشترک ثبت می‌شوند:

```bash
tail -f logs/phase1.log
tail -f logs/phase2.log
```

ابزارهای اختیاری `sudo apt install -y gdb valgrind strace psmisc iproute2` هستند. دستور `strace -f -e trace=process,network,file ./build/library_phase1 --scenario-dir scenarios/basic --log-file logs/trace.log` syscallهای فرایند و شبکه را دنبال می‌کند.

## پاک‌سازی و رفع اشکال

```bash
rm -rf build
cmake --preset debug
cmake --build build --parallel
```

در صورت اشغال پورت، `ss -ltnp` را بررسی کنید یا `--port 0` بدهید. اگر scenario پیدا نشد، مطمئن شوید پوشه فایل regular با پسوند `.txt` و نام معتبر دارد. شکست ثبت تکراری، کتاب ناموجود، کاربر نامعتبر و بازگرداندن کتاب توسط شخص اشتباه، شکست منطقی مورد انتظار است. جزئیات بیشتر در `docs/troubleshooting.md` است.
