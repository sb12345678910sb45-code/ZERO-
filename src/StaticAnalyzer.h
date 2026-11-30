#pragma once
#include <QString>
namespace StaticAnalyzer {
QString analyzePe(const QString &path);
QString scanYaraSubset(const QString &samplePath, const QString &rulesPath);
bool selfTest(QString *error = nullptr);
}
