#include <QApplication>

#include "PreviewMainWindow.h"

int main(int argc, char* argv[]) {
  QApplication app(argc, argv);
  app.setApplicationName(QStringLiteral("prismlauncher-ui-preview"));
  app.setApplicationDisplayName(QStringLiteral("PrismLauncher UI Preview"));
  app.setOrganizationName(QStringLiteral("PrismLauncher"));

  PreviewMainWindow window;
  window.show();

  return app.exec();
}
