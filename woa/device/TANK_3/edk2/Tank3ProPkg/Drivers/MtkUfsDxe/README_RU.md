# MtkUfsDxe v0.3 — UTRL readiness correction

Включён в Tank3ProPkg.dsc, но не запускает UFS-команды автоматически.

Исправления:
- UTRLRSR.R (bit 0) используется только как Run/Stop control.
- UTRLRDY проверяется в HCS (bit 1), а не в UTRLRSR.
- Остановка UTRL ожидает HCS.UTRLRDY=0; запуск — HCS.UTRLRDY=1.
- Проверяется выравнивание UTRL на 1024 байта и CAP.64AS для адресов выше 4 ГиБ.
- UIC transport проверяет HCS.UCRDY, очищает только IS.UCCS, сохраняет UICARG2 до ACK и проверяет код результата.
- MMIO read/write имеют проверки диапазона и барьеры.

Ограничения:
- UfsExecScsi намеренно возвращает EFI_UNSUPPORTED: DMA/IOMMU mapping, UCD/UTRD/PRDT submission, doorbell и recovery ещё не реализованы.
- Не интегрирован EFI_BLOCK_IO_PROTOCOL.
- Не включать аппаратное выполнение, пока не реализована MT6895 power/clock/reset/PHY последовательность и не подтверждён MMIO range.
- EDK2 build и аппаратная проверка не выполнялись.
