#pragma once

#include "presentation/PresentationTypes.h"

#include <QString>
#include <QSqlDatabase>

namespace churchpresenter {

class PresentationRepository final {
public:
    explicit PresentationRepository(QString databasePath);
    ~PresentationRepository();
    bool open();
    [[nodiscard]] QVector<Presentation> presentations(PresentationType type) const;
    [[nodiscard]] Presentation presentation(const QString &id) const;
    QString save(Presentation item);
    bool remove(const QString &id);

private:
    friend class EventRepository;
    // Caller owns the transaction; this helper never begins, commits or rolls back.
    static QString saveInTransaction(Presentation item, const QSqlDatabase &database);
    QString m_databasePath;
    QString m_connectionName;
};

} // namespace churchpresenter
