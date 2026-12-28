# AI motoru bağlantısı (tasarım, henüz uygulanmadı)
- Motor ayrı bir yerel programdır; yalnızca 127.0.0.1 dinler ve oturum anahtarı ister.
- Her istek: `{"protocol":1,"type":"analyze|separateStems|generateMidi","request":{...}}` -> `jobId`
- Durum: `queued | running (progress 0-1) | done | failed (message) | cancelled`
- Büyük ses dosyaları gönderilmez, dosya yolu gönderilir.
- Notalar Model.h alanlarıyla döner: layer, pitch, start (vuruş), length, velocity, ayrıca confidence.
- İstekler arayüz dışı iş parçacığında çalışır; ses iş parçacığı motora hiç dokunmaz.
