# 第三方套件的煙霧測試（M0）：確認 Qt HttpServer 能在本機收發請求。M3 有正式測試後可以移除。
# （Lua + sol2 的煙霧測試已由 tests/script 的正式測試取代）
geobim_add_test(tst_httpserver_smoke Qt6::HttpServer Qt6::Network)
