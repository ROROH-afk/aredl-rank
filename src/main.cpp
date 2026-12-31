#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <string>
#include <unordered_map>

using namespace geode::prelude;

// ID du niveau -> rang, garde en memoire jusqu'a la fermeture du jeu
static std::unordered_map<int, int> s_ranks;

class $modify(AredlLayer, LevelInfoLayer) {
    struct Fields {
        async::TaskHolder<web::WebResponse> m_request;
        CCLabelBMFont* m_label = nullptr;
    };

    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        // uniquement les demons classiques (10 etoiles, pas de platformer)
        if (level->m_stars.value() != 10 || level->isPlatformer() || !m_difficultySprite) return true;

        auto label = CCLabelBMFont::create("AREDL ...", "goldFont.fnt");
        label->setScale(0.5f);
        label->setPosition(m_difficultySprite->getPosition() + ccp(0.f, 45.f));
        this->addChild(label, 10);
        m_fields->m_label = label;

        if (!s_ranks.empty()) {
            this->showRank();
            return true;
        }

        m_fields->m_request.spawn(
            web::WebRequest().get("https://api.aredl.net/v2/api/aredl/levels"),
            [this](web::WebResponse res) {
                if (res.ok()) {
                    auto json = res.json();
                    if (json.isOk()) {
                        for (auto const& item : json.unwrap()) {
                            auto id = item["level_id"].asInt();
                            auto pos = item["position"].asInt();
                            if (!id.isOk() || !pos.isOk()) continue;

                            auto status = item["status"].asString();
                            if (status.isOk() && status.unwrap() == "Legacy") continue;

                            int levelID = static_cast<int>(id.unwrap());
                            int rank = static_cast<int>(pos.unwrap());
                            // la version solo passe avant la version 2 joueurs
                            if (item["two_player"].asBool().unwrapOr(false))
                                s_ranks.emplace(levelID, rank);
                            else
                                s_ranks[levelID] = rank;
                        }
                    }
                }
                if (s_ranks.empty()) m_fields->m_label->setString("AREDL indisponible");
                else this->showRank();
            }
        );
        return true;
    }

    void showRank() {
        auto it = s_ranks.find(m_level->m_levelID.value());
        std::string text = "Hors AREDL";
        if (it != s_ranks.end()) text = fmt::format("#{} AREDL", it->second);
        m_fields->m_label->setString(text.c_str());
    }
};
