#include "LoginWizardPage.h"
#include "minecraft/auth/MinecraftAccount.h"
#include "minecraft/auth/AccountList.h"
#include "ui/dialogs/ChooseOfflineNameDialog.h"
#include "ui/dialogs/MSALoginDialog.h"
#include "ui_LoginWizardPage.h"

#include "Application.h"

#include <QPushButton>

LoginWizardPage::LoginWizardPage(QWidget* parent) : BaseWizardPage(parent), ui(new Ui::LoginWizardPage)
{
    ui->setupUi(this);

    // Offline play needs no Microsoft account. Offer it right on the login page
    // so a fresh install never gets stuck on MSA.
    auto* offlineButton = new QPushButton(tr("Play offline (no account)"), this);
    offlineButton->setObjectName("offlineButton");
    if (auto* layout = ui->verticalLayout) {
        layout->addWidget(offlineButton);
    }
    connect(offlineButton, &QPushButton::clicked, this, &LoginWizardPage::on_offline_clicked);
}

LoginWizardPage::~LoginWizardPage()
{
    delete ui;
}

void LoginWizardPage::initializePage() {}

bool LoginWizardPage::validatePage()
{
    // Leaving the wizard without any account would make the launcher unusable
    // until the user finds the account page, so create a local one instead.
    if (APPLICATION->accounts()->accounts().isEmpty()) {
        auto account = MinecraftAccount::createOffline(QStringLiteral("Player"));
        APPLICATION->accounts()->addAccount(account);
        APPLICATION->accounts()->setDefaultAccount(account);
    }
    return true;
}

void LoginWizardPage::on_offline_clicked()
{
    ChooseOfflineNameDialog dialog(tr("Enter the name to use for offline play."), this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    auto account = MinecraftAccount::createOffline(dialog.getUsername());
    if (!account) {
        return;
    }
    APPLICATION->accounts()->addAccount(account);
    APPLICATION->accounts()->setDefaultAccount(account);
    if (wizard()->currentId() == wizard()->pageIds().last()) {
        wizard()->accept();
    } else {
        wizard()->next();
    }
}

void LoginWizardPage::retranslate()
{
    ui->retranslateUi(this);
}

void LoginWizardPage::on_pushButton_clicked()
{
    wizard()->hide();
    auto account = MSALoginDialog::newAccount(nullptr);
    wizard()->show();
    if (account) {
        APPLICATION->accounts()->addAccount(account);
        APPLICATION->accounts()->setDefaultAccount(account);
        if (wizard()->currentId() == wizard()->pageIds().last()) {
            wizard()->accept();
        } else {
            wizard()->next();
        }
    }
}
