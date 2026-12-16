#include "AppConfig.h"

#include "script/LuaEngine.h"

#include <sol/sol.hpp>

#include <QFile>
#include <QFileInfo>

#include <cmath>

AppConfig AppConfig::load(const QString& path)
{
    AppConfig config;
    QFile file(path);
    if (!file.exists()) {
        return config;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        config.error = QStringLiteral("無法開啟 %1").arg(path);
        return config;
    }
    QString code = QString::fromUtf8(file.readAll());
    if (code.startsWith(QChar(0xFEFF))) {
        code.remove(0, 1);
    }

    geobim::script::LuaEngine engine(geobim::script::LuaEngine::Mode::Sandboxed);
    engine.setTimeout(1000);
    const auto result = engine.run(code, QFileInfo(path).fileName());
    if (!result.ok) {
        config.error = result.error.section(QLatin1Char('\n'), 0, 0);   // 只留第一行，不要 traceback
        return config;
    }

    sol::state& lua = engine.state();
    const sol::object mcp = lua["mcp"];
    if (mcp.get_type() == sol::type::lua_nil) {
        return config;
    }
    if (mcp.get_type() != sol::type::table) {
        config.error = QStringLiteral("mcp 必須是表格，例如 mcp = { port = 8765 }");
        return config;
    }
    const sol::table t = mcp.as<sol::table>();

    const sol::object port = t["port"];
    if (port.get_type() == sol::type::number) {
        const double value = port.as<double>();
        if (value >= 1 && value <= 65535 && std::floor(value) == value) {
            config.mcpPort = static_cast<quint16>(value);
        } else {
            config.error = QStringLiteral("mcp.port 必須是 1～65535 的整數");
        }
    } else if (port.get_type() != sol::type::lua_nil) {
        config.error = QStringLiteral("mcp.port 必須是數字");
    }

    const sol::object autostart = t["autostart"];
    if (autostart.get_type() == sol::type::boolean) {
        config.mcpAutostart = autostart.as<bool>();
    } else if (autostart.get_type() != sol::type::lua_nil) {
        config.error = QStringLiteral("mcp.autostart 必須是 true 或 false");
    }
    return config;
}
