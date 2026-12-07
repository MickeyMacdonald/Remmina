// SPDX-License-Identifier: AGPL-3.0-or-later
#include <Matriarchy/Panels.h>
#include <QFileDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QUrl>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setApplicationDisplayName(QObject::tr("Remmina (Matriarchy)"));
    app.setDesktopFileName("remmina-matriarchy");

    QWidget window;
    window.setWindowTitle(app.applicationDisplayName());
    window.setWindowIcon(QIcon::fromTheme("org.remmina.Remmina"));
    auto *layout = new QVBoxLayout(&window);
    auto *header = new Matriarchy::SectionHeader(QObject::tr("Remote desktop"));
    auto *open = new QPushButton(QObject::tr("Open profile…"));
    header->addActionWidget(open);
    layout->addWidget(header);

    auto *label = new QLabel(QObject::tr("&RDP server"));
    auto *server = new QLineEdit;
    server->setPlaceholderText(QObject::tr("Computer name or IP address"));
    label->setBuddy(server);
    layout->addWidget(label);
    layout->addWidget(server);
    auto *connectButton = new QPushButton(QObject::tr("Connect"));
    connectButton->setEnabled(false);
    layout->addWidget(connectButton, 0, Qt::AlignRight);

    auto launch = [&](const QString &destination) {
        if (!QProcess::startDetached("remmina", {"--connect", destination}))
            QMessageBox::warning(&window, app.applicationDisplayName(),
                                 QObject::tr("Could not start Remmina. Check that it is installed and available on PATH."));
    };
    QObject::connect(open, &QPushButton::clicked, [&] {
        auto file = QFileDialog::getOpenFileName(&window, QObject::tr("Open profile"), {},
                                                 QObject::tr("Remote desktops (*.remmina *.rdp)"));
        if (!file.isEmpty())
            launch(file);
    });
    QObject::connect(server, &QLineEdit::textChanged, [&](const QString &text) {
        connectButton->setEnabled(!text.trimmed().isEmpty());
    });
    QObject::connect(server, &QLineEdit::returnPressed, connectButton, &QPushButton::click);
    QObject::connect(connectButton, &QPushButton::clicked, [&] {
        const auto authority = server->text().trimmed();
        QUrl url;
        url.setScheme("rdp");
        url.setAuthority(authority, QUrl::StrictMode);
        if (!url.isValid() || url.host().isEmpty() || authority.contains('@') || url.port() == 0) {
            QMessageBox::warning(&window, app.applicationDisplayName(),
                                 QObject::tr("Enter a computer name or IP address, optionally followed by a port."));
            server->setFocus();
            return;
        }
        launch(QString::fromLatin1(url.toEncoded()));
    });
    window.resize(440, window.sizeHint().height());
    server->setFocus();
    window.show();
    return app.exec();
}
