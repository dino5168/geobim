# geobim_mcp 的單元測試：在 127.0.0.1 開一個隨機 port，用 QNetworkAccessManager 送 HTTP 請求
geobim_add_test(tst_mcpserver geobim_mcp Qt6::Network)
