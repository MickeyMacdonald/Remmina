// SPDX-License-Identifier: AGPL-3.0-or-later
#include "SessionTheme.h"
#include <glib.h>
#include <Matriarchy/Identity.h>
#include <Matriarchy/Panels.h>
#include <Matriarchy/Widgets.h>
#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QStandardPaths>
#include <QUuid>
#include <QUrl>
#include <memory>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <cstdio>

using KeyFile = std::unique_ptr<GKeyFile, decltype(&g_key_file_unref)>;

static QString field(GKeyFile *profile, const char *key)
{
    g_autofree char *value = g_key_file_get_string(profile, "remmina", key, nullptr);
    return QString::fromUtf8(value);
}

static QUrl endpoint(const QString &input)
{
    QUrl url;
    url.setScheme("rdp");
    url.setAuthority(input.trimmed(), QUrl::StrictMode);
    return url;
}

static QDir profileDirectory()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/profiles");
}

static QJsonArray savedConnections()
{
    QJsonArray entries;
    for (const auto &entry : profileDirectory().entryInfoList({"*.remmina"}, QDir::Files, QDir::Name)) {
        KeyFile profile(g_key_file_new(), g_key_file_unref);
        if (g_key_file_load_from_file(profile.get(), QFile::encodeName(entry.absoluteFilePath()), G_KEY_FILE_NONE, nullptr))
            entries.append(QJsonObject{{"id", entry.fileName()}, {"name", field(profile.get(), "name")},
                                       {"protocol", field(profile.get(), "protocol")}});
    }
    return entries;
}

static bool openSession(const QString &target)
{
    QProcess session;
    session.setProgram(REMMINA_CLIENT);
    session.setArguments({"--gapplication-app-id=org.matriarchy.Kinfolk.Viewer", "--connect", target});
    auto env = QProcessEnvironment::systemEnvironment();
    if (prepareSessionTheme()) env.insert("GTK_THEME", "KinfolkSession");
    session.setProcessEnvironment(env);
    return session.startDetached();
}

static bool openSaved(const QString &id)
{
    if (id != QFileInfo(id).fileName() || !id.endsWith(".remmina")) return false;
    const auto path = profileDirectory().filePath(id);
    KeyFile profile(g_key_file_new(), g_key_file_unref);
    if (!g_key_file_load_from_file(profile.get(), QFile::encodeName(path), G_KEY_FILE_NONE, nullptr)) return false;
    if (field(profile.get(), "protocol") != "SSH") return openSession(path);
    const auto url = endpoint(field(profile.get(), "server"));
    if (!url.isValid() || url.host().isEmpty() || !url.userInfo().isEmpty()) return false;
    QStringList args{"-e", "ssh", "-p", QString::number(url.port(22))};
    const auto user = field(profile.get(), "username");
    if (!user.isEmpty()) args << "-l" << user;
    args << "--" << url.host();
    return QProcess::startDetached("xdg-terminal-exec", args);
}

int main(int argc, char **argv)
{
    if (argc > 1 && (QByteArray(argv[1]) == "--list-connections" || QByteArray(argv[1]) == "--connect-saved")) {
        QCoreApplication cli(argc, argv);
        cli.setApplicationName("remmina-matriarchy");
        if (cli.arguments().value(1) == "--list-connections") {
            puts(QJsonDocument(savedConnections()).toJson(QJsonDocument::Compact).constData());
            return 0;
        }
        return argc == 3 && openSaved(cli.arguments().at(2)) ? 0 : 1;
    }
    QApplication app(argc, argv);
    const bool tile = app.arguments().contains("--tile");
    app.setApplicationName("remmina-matriarchy");
    app.setApplicationDisplayName(QObject::tr("Kinfolk"));
    app.setDesktopFileName(tile ? "kinfolk-tile" : "remmina-matriarchy");
    Matriarchy::applyTheme(app);
    app.setStyleSheet(Matriarchy::controlsStyle());
    QWidget window;
    window.setWindowTitle(app.applicationDisplayName());
    window.setWindowIcon(QIcon::fromTheme("org.remmina.Remmina"));
    auto *layout = new QVBoxLayout(&window);
    if (!tile) layout->setSizeConstraint(QLayout::SetFixedSize);
    else layout->setAlignment(Qt::AlignTop);
    auto *overview = new QWidget;
    auto *home = new QVBoxLayout(overview);
    auto *header = new Matriarchy::SectionHeader(QObject::tr("Kinfolk"));
    auto *add = new QPushButton(QObject::tr("New connection…"));
    auto *open = new QPushButton(QObject::tr("Open profile…"));
    header->addActionWidget(open);
    header->addActionWidget(add);
    home->addWidget(header);

    auto *library = new QScrollArea;
    library->setFrameShape(QFrame::NoFrame);
    library->setWidgetResizable(true);
    library->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    library->setAccessibleName(QObject::tr("Saved connections"));
    auto *cards = new QWidget;
    auto *rows = new QVBoxLayout(cards);
    rows->setContentsMargins(0, 0, 0, 0);
    rows->setAlignment(Qt::AlignTop);
    library->setWidget(cards);
    home->addWidget(library);

    auto *actions = new QHBoxLayout;
    auto *quick = new QLineEdit;
    quick->setAccessibleName(QObject::tr("Quick connect"));
    quick->setPlaceholderText(QObject::tr("Computer name or IP address"));
    auto *connect = new QPushButton(QObject::tr("Quick connect"));
    actions->addWidget(quick);
    actions->addWidget(connect);
    home->addLayout(actions);
    layout->addWidget(overview);

    auto *editor = new QWidget;
    auto *form = new QFormLayout(editor);
    form->addRow(new Matriarchy::SectionHeader(QObject::tr("New RDP connection")));
    auto textField = [&](const QString &label) {
        auto *input = new QLineEdit;
        form->addRow(label, input);
        return input;
    };
    auto *name = textField(QObject::tr("Connection name"));
    auto *host = textField(QObject::tr("Computer"));
    auto *port = new Matriarchy::NumberField;
    port->setRange(1, 65535);
    form->addRow(QObject::tr("Port"), port);
    auto *user = textField(QObject::tr("Username"));
    auto *domain = textField(QObject::tr("Domain"));
    auto *gateway = textField(QObject::tr("RD Gateway"));
    auto *display = new QComboBox;
    display->addItem(QObject::tr("Fit initial window"), 2);
    display->addItem(QObject::tr("Match local display"), 1);
    form->addRow(QObject::tr("Desktop size"), display);
    auto *audio = new QComboBox;
    audio->addItem(QObject::tr("On this computer"), "local");
    audio->addItem(QObject::tr("On remote computer"), "remote");
    audio->addItem(QObject::tr("Off"), "off");
    form->addRow(QObject::tr("Audio"), audio);
    auto *clipboard = new Matriarchy::SwitchRow(QObject::tr("Share clipboard"));
    form->addRow(clipboard);
    auto *footer = new QHBoxLayout;
    auto *cancel = new QPushButton(QObject::tr("Cancel"));
    auto *save = new QPushButton(QObject::tr("Save"));
    auto *saveConnect = new QPushButton(QObject::tr("Save and connect"));
    footer->addWidget(cancel);
    footer->addStretch();
    footer->addWidget(save);
    footer->addWidget(saveConnect);
    form->addRow(footer);
    layout->addWidget(editor);
    editor->hide();

    const auto profiles = profileDirectory();
    auto warn = [&](const QString &message) {
        QMessageBox::warning(&window, app.applicationDisplayName(), message);
    };
    auto launch = [&](const QString &target) {
        if (!openSession(target))
            warn(QObject::tr("Could not start the installed Remmina client."));
    };
    auto validHost = [](const QString &value) {
        const auto url = endpoint(value);
        return url.isValid() && !url.host().isEmpty() && url.port() != 0 &&
               !value.contains('@') && !value.trimmed().endsWith(':');
    };
    QPushButton *firstConnection = nullptr;
    auto addConnection = [&](const QString &title, const QString &protocol, const QString &path) {
        auto *card = new QWidget;
        auto *row = new QHBoxLayout(card);
        row->setContentsMargins(4, 4, 4, 4);
        row->addWidget(new Matriarchy::ContactCircle(title, 32));
        auto *label = new QLabel(title);
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        row->addWidget(label, 1);
        row->addWidget(new Matriarchy::StatusBadge(protocol));
        auto *start = new QPushButton(QObject::tr("Connect"));
        start->setAccessibleName(QObject::tr("Connect to %1").arg(title));
        row->addWidget(start);
        QObject::connect(start, &QPushButton::clicked, [&, path] {
            if (!openSaved(QFileInfo(path).fileName())) warn(QObject::tr("Could not open the saved connection."));
        });
        if (!firstConnection) firstConnection = start;
        rows->addWidget(card);
        library->setFixedHeight(qMin(rows->sizeHint().height() + 2, 250));
        library->show();
    };
    library->hide();
    for (const auto &value : savedConnections()) {
        const auto item = value.toObject();
        addConnection(item["name"].toString(), item["protocol"].toString(), profiles.filePath(item["id"].toString()));
    }
    connect->setEnabled(false);
    QObject::connect(quick, &QLineEdit::textChanged, [&](const QString &text) {
        connect->setEnabled(validHost(text));
    });
    QObject::connect(connect, &QPushButton::clicked, [&] {
        launch(QString::fromLatin1(endpoint(quick->text()).toEncoded()));
    });
    QObject::connect(quick, &QLineEdit::returnPressed, connect, &QPushButton::click);
    QObject::connect(open, &QPushButton::clicked, [&] {
        auto path = QFileDialog::getOpenFileName(&window, QObject::tr("Open profile"), {},
                                                 QObject::tr("Remote desktops (*.remmina *.rdp)"));
        if (!path.isEmpty()) launch(path);
    });
    auto showHome = [&] {
        editor->hide();
        overview->show();
        if (firstConnection) firstConnection->setFocus(); else quick->setFocus();
    };
    QObject::connect(cancel, &QPushButton::clicked, showHome);
    QObject::connect(add, &QPushButton::clicked, [&] {
        for (auto *input : {name, user, domain, gateway}) input->clear();
        const auto url = endpoint(quick->text());
        host->setText(url.host(QUrl::EncodeUnicode));
        port->setValue(url.port(3389));
        display->setCurrentIndex(0);
        audio->setCurrentIndex(0);
        clipboard->setChecked(true);
        overview->hide();
        editor->show();
        name->setFocus();
    });
    auto saveProfile = [&](bool startSession) {
        auto address = host->text().trimmed();
        if (address.count(':') > 1 && !address.startsWith('[')) address = '[' + address + ']';
        auto url = endpoint(address);
        if (!validHost(address) || url.port() != -1) {
            warn(QObject::tr("Enter the computer name or IP address. Use the Port field for its port."));
            host->setFocus();
            return;
        }
        url.setPort(port->value());
        const auto title = name->text().trimmed().isEmpty() ? url.host() : name->text().trimmed();
        KeyFile profile(g_key_file_new(), g_key_file_unref);
        auto put = [&](const char *key, const QString &value) {
            g_key_file_set_string(profile.get(), "remmina", key, value.toUtf8());
        };
        put("protocol", "RDP");
        put("server", url.authority(QUrl::FullyEncoded));
        put("name", title);
        put("username", user->text().trimmed());
        put("domain", domain->text().trimmed());
        put("gateway_server", gateway->text().trimmed());
        put("resolution_mode", display->currentData().toString());
        put("sound", audio->currentData().toString());
        put("disableclipboard", clipboard->isChecked() ? "0" : "1");
        const QString path = profiles.filePath(QUuid::createUuid().toString(QUuid::WithoutBraces) + ".remmina");
        QSaveFile file(path);
        gsize size = 0;
        g_autofree char *data = g_key_file_to_data(profile.get(), &size, nullptr);
        if (!profiles.mkpath(".") || !file.open(QIODevice::WriteOnly) ||
            !file.setPermissions(QFile::ReadOwner | QFile::WriteOwner) ||
            file.write(data, size) != qint64(size) || !file.commit()) {
            warn(QObject::tr("Could not save the connection profile."));
            return;
        }
        addConnection(title, QStringLiteral("RDP"), path);
        showHome();
        if (startSession) launch(path);
    };
    QObject::connect(save, &QPushButton::clicked, [&] { saveProfile(false); });
    QObject::connect(saveConnect, &QPushButton::clicked, [&] { saveProfile(true); });
    if (firstConnection) firstConnection->setFocus(); else quick->setFocus();
    window.show();
    return app.exec();
}
