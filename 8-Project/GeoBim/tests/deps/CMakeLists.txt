# 第三方套件的煙霧測試（M0）：確認 Lua + sol2 能用 MSVC + C++20 編譯執行，
# Qt HttpServer 能在本機收發請求。M1 / M3 有正式測試後可以移除。
geobim_add_test(tst_lua_smoke lua::lua sol2::sol2)
geobim_add_test(tst_httpserver_smoke Qt6::HttpServer Qt6::Network)
