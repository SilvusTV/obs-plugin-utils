#pragma once
#include <QString>

struct Separator {
    bool active = false;
    QString title;
};

inline Separator parse_separator(const QString &name)
{
    if (name == QStringLiteral("----"))
        return {true, {}};
    if (name.size() <= 6 || !name.startsWith(QStringLiteral("-- ")) ||
        !name.endsWith(QStringLiteral(" --")))
        return {};
    const auto title = name.mid(3, name.size() - 6).trimmed();
    return {!title.isEmpty(), title};
}
