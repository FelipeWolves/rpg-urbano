#include "rpg/atlas.hpp"
#include "rpg/startup_presentation.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>

using namespace rpg::atlas;
void check(bool ok){if(!ok){throw std::runtime_error("Atlas QA contract failed");}}

int main(){
    try{
        QaProgress progress;
        check(qa_entries().size()==4 && qa_correlations().size()==4);
        const auto entries=qa_entries();
        const auto guard=std::ranges::find(entries,"guardia",&Entry::id);
        check(guard!=entries.end() && guard->kind==EntryKind::Character && guard->faction=="vigias" && !guard->relevance.empty());
        check(std::ranges::all_of(qa_correlations(),[](const Correlation& link){return !link.title.empty() && !link.story.empty();}));
        check(!progress.registered("guardia") && !progress.register_entry("inexistente"));
        check(progress.state("inexistente")==CorrelationState::Unknown && !progress.claim("inexistente"));
        check(progress.state("juramento")==CorrelationState::Locked);
        check(progress.register_entry("guardia") && !progress.register_entry("guardia"));
        check(!progress.claim("juramento"));
        check(progress.register_entry("vigias") && progress.register_entry("mensageiro") && progress.register_entry("apagao"));
        check(progress.state("juramento")==CorrelationState::Available);
        check(progress.state("capa-literaria")==CorrelationState::Locked);
        progress.register_physical_cover();
        check(progress.state("capa-literaria")==CorrelationState::Available);
        check(!progress.claim("revezamento") && !progress.claim("mensagem"));
        const auto first=progress.claim("juramento");
        check(first && first->reward.kind==RewardKind::CharacterToken && first->reward.quantity==2);
        check(progress.state("juramento")==CorrelationState::Claimed && !progress.claim("juramento"));
        check(progress.receipts().size()==1 && !progress.claim("revezamento"));
        const auto second=progress.claim("mensagem");
        check(second && second->reward.kind==RewardKind::Item);
        const auto third=progress.claim("revezamento");
        check(third && third->reward.kind==RewardKind::Buff && progress.receipts().size()==3);
        QaProgress story;
        register_story_qa_completion(story,"entrada");
        register_story_qa_completion(story,"entrada");
        register_story_qa_completion(story,"saida");
        check(story.registered("vigias") && !story.registered("guardia"));
        check(story.state("juramento")==CorrelationState::Locked);
        register_story_qa_completion(story,"sombra");
        register_story_qa_completion(story,"luz");
        register_story_qa_completion(story,"acesso");
        check(story.registered("mensageiro") && story.state("juramento")==CorrelationState::Available);
        register_story_qa_completion(story,"chefe");
        check(story.registered("apagao") && story.state("revezamento")==CorrelationState::Locked);
        check(story.receipts().empty());
        rpg::presentation::LiteraryCoverQa cover;
        cover.has_item=true;
        rpg::presentation::LiteraryCoverQa restored;
        QaProgress reloaded;
        check(decode_literary_qa(encode_literary_qa(cover,progress),restored,reloaded));
        check(restored.has_item && !restored.unlocked() && !restored.physical_selected());
        check(reloaded.receipts().size()==3 && !reloaded.claim("juramento"));
        cover.book_complete=true;
        check(cover.unlock() && cover.select_physical(true));
        check(progress.claim("capa-literaria").has_value());
        const auto saved=encode_literary_qa(cover,progress);
        check(decode_literary_qa(saved,restored,reloaded) && encode_literary_qa(restored,reloaded)==saved);
        check(restored.unlocked() && restored.physical_selected() && !restored.has_item);
        check(!restored.unlock() && reloaded.state("capa-literaria")==CorrelationState::Claimed);
        check(!reloaded.claim("capa-literaria") && reloaded.receipts().size()==4);
        check(restored.select_physical(false) && reloaded.physical_cover_registered());
        check(!decode_literary_qa(saved+"claim capa-literaria\n",restored,reloaded));
        check(!decode_literary_qa("literary-qa-v1\n0001\n",restored,reloaded));
        check(!decode_literary_qa("literary-qa-v1\n1110\n",restored,reloaded));
        check(restored.unlocked() && !restored.physical_selected() && reloaded.receipts().size()==4);
        std::cout<<"ATLAS_QA_TESTS_RESULT passed\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<error.what()<<'\n';return 1;
    }
}
