# راهنمای دفاع و نمایش

۱. ساخت و تست را نشان دهید:

```bash
cmake --preset debug && cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

توضیح دهید که دو executable مستقل وجود دارد و تست‌ها واقعاً subprocess و TCP ایجاد می‌کنند.

۲. فاز اول را با `./build/library_phase1 --scenario-dir scenarios/concurrent --log-file logs/phase1.log` اجرا کنید. در ترمینال دوم `pstree -p`، `ps -eLf` و `ss -ltnp` را اجرا کنید. به Creator، Library، دو service، client processها و handler PIDها اشاره کنید.

۳. `tail -f logs/phase1.log` را نشان دهید و توضیح دهید که `flock` خطوط کامل را محافظت می‌کند و handler داده را مستقیم لمس نمی‌کند.

۴. فاز دوم را اجرا کنید: `./build/library_phase2 --scenario-dir scenarios/concurrent --log-file logs/phase2.log`. با `ps -eLf` چند TID در یک Library PID و یک Client PID را نشان دهید. در log، `READ_LOCK_ACQUIRED` و `WRITE_LOCK_ACQUIRED` را پیدا کنید.

۵. برای race demonstration توضیح دهید که چند client یک کتاب را درخواست می‌کنند، اما check و update زیر یک exclusive Books lock است؛ بنابراین فقط یک lend هم‌زمان موفق می‌شود. Return مالکیت borrower را بررسی می‌کند.

۶. پروتکل را با `tests/integration.py --build-dir build` و stress را با `tests/stress.py --build-dir build --clients 10` نشان دهید. خروجی واقعی را به عنوان evidence نگه دارید؛ عددی که اجرا نشده است ادعا نکنید.

سؤالات محتمل: چرا `fork`؟ چون فاز اول isolation و process hierarchy را نمایش می‌دهد. چرا `waitpid`؟ برای جلوگیری از zombie. چرا TCP؟ چون ارتباط مستقل و stream semantics واقعی لازم است. چرا check و update باید یک lock باشند؟ چون در غیر این صورت دو reader می‌توانند هر دو availability را ببینند. چرا `std::mutex` کافی نیست؟ چون mutex معمولی بین address spaceهای مستقل مشترک نیست. چرا Phase 2 سرویس ندارد؟ چون جدول مستقیماً در Library Process مشترک است.
