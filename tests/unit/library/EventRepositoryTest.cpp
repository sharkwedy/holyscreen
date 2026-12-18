#include "library/EventRepository.h"
#include "library/PresentationRepository.h"

#include <QTemporaryDir>
#include <QTest>

using namespace churchpresenter;

class EventRepositoryTest final : public QObject {
    Q_OBJECT
private slots:
    void persistsOrderedMixedPlaylist()
    {
        QTemporaryDir directory;
        EventRepository repository(directory.filePath("presenter.db"));
        QVERIFY(repository.open());
        const auto id = repository.saveEvent(Event{.title="Culto de domingo", .scheduledAt="2026-08-16T19:00:00"});
        QVERIFY(!id.isEmpty());
        QVERIFY(repository.addItem(id, PlaylistItem{.type=PlaylistItemType::Song,.referenceId="song",.title="Louvor",.durationMs=180000}));
        QVERIFY(repository.addItem(id, PlaylistItem{.type=PlaylistItemType::Video,.referenceId="video",.title="Aviso",.durationMs=30000}));
        auto items=repository.items(id);
        QCOMPARE(items.size(),2);
        QCOMPARE(repository.totalDurationMs(id),210000);
        QVERIFY(repository.moveItem(items[1].id,0));
        items=repository.items(id);
        QCOMPARE(items[0].referenceId,QStringLiteral("video"));
        QVERIFY(repository.removeItem(items[1].id));
        QCOMPARE(repository.items(id).size(),1);
        QCOMPARE(repository.events().size(),1);
        QVERIFY(repository.removeEvent(id));
        QVERIFY(repository.events().isEmpty());
    }
    void syncIsAtomicAcrossPresentationsAndPlaylist()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto db = directory.filePath("presenter.db");
        EventRepository events(db);
        PresentationRepository presentations(db);
        QVERIFY(events.open());
        QVERIFY(presentations.open());
        Presentation original{.id="song", .type=PresentationType::Song, .title="Original"};
        original.slides = {{.id="verse", .text="Original verse"}};
        original.sequence = {"verse"};
        QCOMPARE(presentations.save(original), original.id);
        Presentation outside{.id="outside", .title="Unrelated"};
        outside.slides = {{.id="foreign-slide", .text="Unrelated verse"}};
        QCOMPARE(presentations.save(outside), outside.id);

        const Event first{.id="first", .title="First", .scheduledAt=""};
        const Event second{.id="second", .title="Second", .scheduledAt=""};
        QCOMPARE(events.saveEvent(first), first.id);
        QCOMPARE(events.saveEvent(second), second.id);
        const PlaylistItem foreign{.id="foreign-item", .type=PlaylistItemType::Song, .referenceId="song", .title="Existing"};
        const PlaylistItem own{.id="own-item", .type=PlaylistItemType::Song, .referenceId="song", .title="Own"};
        QVERIFY(events.addItem(first.id, foreign));
        QVERIFY(events.addItem(second.id, own));

        auto changed = original;
        changed.title = "Changed";
        changed.slides[0].text = "Changed verse";
        auto changedEvent = second;
        changedEvent.title = "Changed event";
        Presentation conflict{.id="new-song", .title="Conflicting slide"};
        conflict.slides = {{.id="foreign-slide", .text="Must not replace"}};

        auto import = [&](const QVector<PlaylistItem> &items, const QVector<Presentation> &incoming) {
            return events.replaceEventForSync(changedEvent, items, incoming);
        };

        QVERIFY(!import({foreign}, {changed}));
        QCOMPARE(presentations.presentation(original.id).title, original.title);
        QCOMPARE(presentations.presentation(original.id).slides[0].text, original.slides[0].text);
        QCOMPARE(events.event(second.id).title, second.title);
        QCOMPARE(events.items(second.id)[0].id, own.id);

        QVERIFY(!import({own}, {changed, conflict}));
        QCOMPARE(presentations.presentation(original.id).title, original.title);
        QCOMPARE(presentations.presentation(original.id).slides[0].text, original.slides[0].text);
        QVERIFY(presentations.presentation(conflict.id).id.isEmpty());
        QCOMPARE(events.event(second.id).title, second.title);
        QCOMPARE(events.items(second.id)[0].id, own.id);

        // Accepted bundle changes both stores; retry is idempotent.
        for (int attempt = 0; attempt < 2; ++attempt) {
            QVERIFY(import({own}, {changed}));
            QCOMPARE(presentations.presentation(original.id).title, changed.title);
            QCOMPARE(presentations.presentation(original.id).slides[0].text, changed.slides[0].text);
            QCOMPARE(presentations.presentation(original.id).sequence, changed.sequence);
            QCOMPARE(events.event(second.id).title, changedEvent.title);
            QCOMPARE(events.items(second.id).size(), 1);
            QCOMPARE(events.items(second.id)[0].id, own.id);
        }
        QCOMPARE(events.event(first.id).title, first.title);
        QCOMPARE(events.items(first.id)[0].id, foreign.id);
        QCOMPARE(presentations.presentation(outside.id).slides[0].text, outside.slides[0].text);
    }

};

QTEST_MAIN(EventRepositoryTest)
#include "EventRepositoryTest.moc"
