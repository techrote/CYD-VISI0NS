# Parametric FX sweep

Physical measurements are frame-service intervals, not optical panel scanout.
The firmware renders native 320x240 RGB565; the tool never draws overlays or scales the image.

Firmware SHA-256: `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`  
Source provenance: `PROVENANCE,source_digest=b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a,sketch_md5=e6e0a6448d335461735a252963c699c1,build=Dec  2 2026 06:55:38`  
Transport: `{'transfer': 'stream', 'rows': 16, 'pipe': 1}`

Target: `24` fps (interval p95 × target fps ≤ 1,000,000)  
| Run | Repeat | Parameters | Render p50/p95 (µs) | Interval p50/p95 (µs) | Heap free/largest/min (B) | Target |
| ---: | ---: | --- | ---: | ---: | ---: | :---: |
| 0 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,490/38,498 | 38,496/38,504 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,490/38,497 | 38,497/38,503 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 0 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=1 | 38,490/38,497 | 38,497/38,504 | 235,276/110,580/160,776 (integrity=1) | PASS |
| 1 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=2 | 48,486/48,493 | 48,493/48,500 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 1 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=2 | 48,486/48,493 | 48,492/48,500 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 1 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=2 | 48,486/48,494 | 48,492/48,500 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=3 | 55,903/55,904 | 55,910/55,911 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=3 | 55,903/55,904 | 55,910/55,911 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 2 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=3 | 55,903/55,904 | 55,910/55,911 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=4 | 63,650/63,652 | 63,656/63,658 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=4 | 63,650/63,652 | 63,656/63,658 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 3 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=1, blend=1, detail=4 | 63,650/63,652 | 63,656/63,658 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,139/49,147 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 4 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=1 | 49,133/49,141 | 49,140/49,147 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 5 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=2 | 69,122/69,129 | 69,128/69,136 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 5 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=2 | 69,122/69,129 | 69,128/69,136 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 5 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=2 | 69,122/69,130 | 69,128/69,136 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 6 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=3 | 83,952/83,952 | 83,958/83,959 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 6 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=3 | 83,951/83,952 | 83,958/83,959 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 6 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=3 | 83,951/83,952 | 83,958/83,959 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 7 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=4 | 99,427/99,434 | 99,433/99,441 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 7 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=4 | 99,427/99,434 | 99,433/99,441 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 7 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=2, blend=1, detail=4 | 99,427/99,434 | 99,433/99,441 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 8 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=1 | 59,459/59,467 | 59,466/59,473 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 8 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=1 | 59,459/59,467 | 59,466/59,473 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 8 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=1 | 59,459/59,467 | 59,466/59,473 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 9 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=2 | 89,436/89,444 | 89,443/89,450 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 9 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=2 | 89,436/89,444 | 89,443/89,450 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 9 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=2 | 89,436/89,444 | 89,443/89,450 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 10 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=3 | 111,680/111,681 | 111,686/111,687 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 10 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=3 | 111,680/111,681 | 111,686/111,687 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 10 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=3 | 111,679/111,681 | 111,686/111,687 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 11 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=4 | 134,892/134,892 | 134,898/134,899 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 11 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=4 | 134,891/134,892 | 134,898/134,899 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 11 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=3, blend=1, detail=4 | 134,891/134,892 | 134,898/134,899 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 12 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=1 | 69,769/69,770 | 69,775/69,777 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 12 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=1 | 69,769/69,770 | 69,775/69,776 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 12 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=1 | 69,769/69,770 | 69,775/69,776 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 13 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 13 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,754/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 13 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=2 | 109,747/109,749 | 109,753/109,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 14 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=3 | 139,401/139,409 | 139,407/139,415 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 14 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=3 | 139,401/139,409 | 139,407/139,415 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 14 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=3 | 139,401/139,409 | 139,407/139,415 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 15 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=4 | 170,351/170,359 | 170,357/170,365 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 15 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=4 | 170,351/170,359 | 170,357/170,365 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 15 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=4, blend=1, detail=4 | 170,351/170,359 | 170,357/170,365 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 16 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=1 | 80,084/80,091 | 80,090/80,097 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 16 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=1 | 80,083/80,091 | 80,090/80,097 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 16 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=1 | 80,083/80,090 | 80,090/80,097 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 17 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=2 | 130,055/130,059 | 130,062/130,068 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 17 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=2 | 130,055/130,063 | 130,062/130,069 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 17 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=2 | 130,055/130,060 | 130,062/130,067 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 18 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=3 | 167,128/167,136 | 167,134/167,142 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 18 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=3 | 167,128/167,135 | 167,134/167,142 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 18 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=3 | 167,128/167,135 | 167,134/167,142 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 19 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=4 | 205,819/205,820 | 205,825/205,826 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 19 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=4 | 205,819/205,820 | 205,825/205,826 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 19 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=5, blend=1, detail=4 | 205,819/205,820 | 205,825/205,826 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 20 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=1 | 90,395/90,403 | 90,402/90,410 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 20 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=1 | 90,396/90,403 | 90,402/90,409 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 20 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=1 | 90,396/90,403 | 90,402/90,409 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 21 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=2 | 150,362/150,370 | 150,369/150,376 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 21 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=2 | 150,362/150,370 | 150,369/150,376 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 21 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=2 | 150,362/150,370 | 150,369/150,376 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 22 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=3 | 194,859/194,861 | 194,865/194,867 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 22 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=3 | 194,859/194,861 | 194,865/194,867 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 22 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=3 | 194,859/194,861 | 194,865/194,867 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 23 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=4 | 241,280/241,287 | 241,286/241,294 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 23 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=4 | 241,280/241,287 | 241,286/241,294 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 23 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=6, blend=1, detail=4 | 241,280/241,287 | 241,286/241,294 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 24 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=1 | 100,723/100,724 | 100,729/100,731 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 24 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=1 | 100,723/100,724 | 100,729/100,731 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 24 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=1 | 100,723/100,724 | 100,729/100,731 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 25 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=2 | 170,679/170,681 | 170,686/170,687 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 25 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=2 | 170,679/170,681 | 170,686/170,687 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 25 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=2 | 170,680/170,681 | 170,686/170,687 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 26 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=3 | 222,585/222,587 | 222,592/222,593 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 26 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=3 | 222,585/222,586 | 222,592/222,593 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 26 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=3 | 222,585/222,587 | 222,592/222,593 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 27 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=4 | 276,747/276,748 | 276,754/276,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 27 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=4 | 276,747/276,748 | 276,754/276,754 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 27 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=7, blend=1, detail=4 | 276,747/276,748 | 276,754/276,755 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 28 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=1 | 111,034/111,035 | 111,040/111,042 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 28 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=1 | 111,034/111,035 | 111,040/111,041 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 28 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=1 | 111,034/111,035 | 111,040/111,042 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 29 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=2 | 190,987/190,987 | 190,993/190,994 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 29 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=2 | 190,987/190,987 | 190,993/190,993 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 29 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=2 | 190,987/190,987 | 190,993/190,994 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 30 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=3 | 250,304/250,312 | 250,311/250,318 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 30 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=3 | 250,304/250,312 | 250,310/250,318 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 30 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=3 | 250,304/250,312 | 250,310/250,318 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 31 | 0 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 312,208/312,216 | 312,215/312,222 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 31 | 1 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 312,208/312,216 | 312,215/312,222 | 235,276/110,580/160,776 (integrity=1) | MISS |
| 31 | 2 | phase=0, speed=4, hue=128, scale_q8=512, layers=8, blend=1, detail=4 | 312,209/312,216 | 312,215/312,222 | 235,276/110,580/160,776 (integrity=1) | MISS |

Snapshots: 0 LCD GRAM readbacks. Raw samples: 11520. Raw serial SHA-256: `6bf3e131fbbe101dbbc9b09e8b5a5e888c8d2d00b550aecca0cefbb7001d5105`.
See `receipt.json`, `events.jsonl`, `serial-rx.bin`, `results.csv`, `samples.csv`, `summary.json` and `snapshots/`.
