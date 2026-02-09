#include "CreateGameFolders.h"
#include "FileSystem.h"
#include "launch/LaunchTask.h"
#include "minecraft/MinecraftInstance.h"

#include <QFileInfo>
#include <nbt_tags.h>
#include <io/stream_writer.h>
#include <sstream>

CreateGameFolders::CreateGameFolders(LaunchTask* parent) : LaunchStep(parent) {}

void CreateGameFolders::executeTask()
{
    auto instance = m_parent->instance();

    if (!FS::ensureFolderPathExists(instance->gameRoot())) {
        emit logLine("Couldn't create the main game folder", MessageLevel::Error);
        emitFailed(tr("Couldn't create the main game folder"));
        return;
    }

    // HACK: this is a workaround for MCL-3732 - 'server-resource-packs' folder is created.
    if (!FS::ensureFolderPathExists(FS::PathCombine(instance->gameRoot(), "server-resource-packs"))) {
        emit logLine("Couldn't create the 'server-resource-packs' folder", MessageLevel::Error);
    }

    QString serversDatPath = FS::PathCombine(instance->gameRoot(), "servers.dat");
    if (!QFileInfo::exists(serversDatPath)) {
        try {
            nbt::tag_compound root;
            nbt::tag_list servers;

            nbt::tag_compound server;
            server.insert("name", "west-end.ru");
            server.insert("ip", "west-end.ru");

            servers.push_back(std::move(server));
            root.insert("servers", std::move(servers));

            std::ostringstream s;
            nbt::io::write_tag("", root, s);
            std::string str = s.str();
            QByteArray val(str.data(), (int)str.size());
            FS::write(serversDatPath, val);
            emit logLine("Created default servers.dat with west-end.ru", MessageLevel::Debug);
        } catch (const std::exception& e) {
            emit logLine(QString("Failed to create servers.dat: %1").arg(e.what()), MessageLevel::Warning);
        }
    }

    emitSucceeded();
}
