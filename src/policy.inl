// Internal transition rules. All scores are relative
// weights. Draw once at a decision boundary, never once per animation frame.
const int hungry=a.hunger>=b.hunger?0:1;
const int dry=a.thirst>=b.thirst?0:1;
const int sleepy=a.fatigue>=b.fatigue?0:1;
const int worried=max(a.anxiety,a.grump)>=max(b.anxiety,b.grump)?0:1;
const int alone=a.lonely>=b.lonely?0:1;
const int active=a.exercise>=b.exercise?0:1;
const int scout=a.explore>=b.explore?0:1;
const float hunger=max(a.hunger,b.hunger);
const float thirst=max(a.thirst,b.thirst);
const float tired=max(a.fatigue,b.fatigue);
const float ready=min(a.fatigue,b.fatigue);
const float want=max(a.exercise,b.exercise);
const float nose=max(a.explore,b.explore);
const float tense=max(max(a.anxiety,a.grump),max(b.anxiety,b.grump));
const float bothStressed=min(max(a.anxiety,a.grump),max(b.anxiety,b.grump));
const float joy=min(a.joy,b.joy);
const float aloneNeed=max(a.lonely,b.lonely);
const float closeness=.55f+.008f*bond;
const float calm=energy==0?1.62f:energy==2?.83f:1.f;
const float drive=energy==0?.35f:energy==2?1.47f:1.f;
const float unwell=max(max(hunger,thirst),tired);
const float freeTime=1.f-.94f*step(61.f,90.f,unwell);
const float mutual=(1.f-step(48.f,79.f,tired))*(1.f-step(31.f,68.f,tense));
const float play=drive*mutual*freeTime;
const float mellow=calm*freeTime;
const float together=closeness*freeTime;
const float urgeFood=step(44.f,79.f,hunger);
const float urgeDrink=step(40.f,78.f,thirst);
const float urgeRest=step(38.f,79.f,tired);
const float meet=step(26.f,81.f,aloneNeed);
const float comfort=step(22.f,63.f,tense);
const float search=step(19.f,79.f,nose);
const float exercise=step(24.f,77.f,want);
const float motion=step(15.f,64.f,min(a.exercise,b.exercise));
const bool feast=min(a.hunger,b.hunger)>=50.f;
const bool nap=ready>=49.f;
const bool cheer=joy>=70.f&&tired<52.f&&tense<32.f;
const bool reassure=tense>=39.f&&bothStressed<32.f;
const float urgentFood=138.f*step(79.f,94.f,hunger);
const float urgentDrink=154.f*step(78.f,94.f,thirst);
const float urgentRest=121.f*step(78.f,95.f,tired);
add(Routine::Roam,-1,2.2f*freeTime);
add(Routine::Eat,hungry,feast?0.f:36.f*urgeFood+urgentFood);
add(Routine::Feast,hungry,feast?12.f+43.f*urgeFood+urgentFood:0.f);
add(Routine::Drink,dry,41.f*urgeDrink+urgentDrink);
add(Routine::Care,sleepy,nap?0.f:29.f*urgeRest+urgentRest);
add(Routine::Nap,sleepy,nap?12.f+36.f*urgeRest+urgentRest:calm*1.5f*urgeRest);
add(Routine::Snooze,sleepy,mellow*(1.1f+11.4f*step(21.f,60.f,ready)));
add(Routine::Yawn,sleepy,mellow*step(16.f,43.f,tired)*(2.f+3.f*step(11.f,45.f,ready)));
add(Routine::Quiet,worried,mellow*(bothStressed>=35.f?31.f:4.f*comfort+1.7f*step(11.f,26.f,tense)));
add(Routine::Walk,scout,freeTime*(1.f-.82f*step(42.f,72.f,tired))*(1.22f+5.7f*search+5.6f*exercise+6.f*comfort+16.f*step(76.f,92.f,want)));
add(Routine::Butterfly,scout,play*(1.8f+12.f*search));
add(Routine::Dash,active,play*(.37f+8.8f*motion*exercise));
add(Routine::Fetch,active,play*(.7f+9.1f*exercise+2.9f*step(39.f,75.f,b.joy)));
add(Routine::Nuzzle,reassure?1-worried:1-alone,together*(2.5f+15.f*meet+9.f*comfort));
add(Routine::Greet,alone,together*(1.7f+4.3f*meet));
add(Routine::Trick,a.joy>=b.joy?0:1,play*(2.f+4.3f*step(38.f,89.f,max(a.joy,b.joy))));
add(Routine::Flower,reassure?1-worried:1-alone,together*(reassure?32.f:1.8f+6.3f*meet+3.f*step(53.f,26.f,joy)));
add(Routine::HighFive,active,cheer?play*(12.f+.129f*bond):0.f);

// A single opportunity to go somewhere. Six sets must not crowd out meals,
// water, a quiet minute apart or invitations to play.
if(frequency&&intermission<=0&&unwell<73&&tense<47){
    float available=(1-step(48.f,73.f,unwell))*(1-step(24.f,47.f,tense));
    float togetherTime=available*(frequency==2?2.9f:1.f);
    float fond=step(36.f,88.f,bond);
    float lazy=step(15.f,48.f,tired);
    add(Routine::Garden,scout,togetherTime*(1.4f+3.8f*search));
    add(Routine::Rain,1-worried,togetherTime*(.91f+2.7f*meet+3.8f*comfort));
    add(Routine::Snow,active,togetherTime*drive*mutual*(1.24f+4.1f*motion));
    add(Routine::Cinema,alone,togetherTime*(1.1f+1.7f*fond+1.6f*step(45.f,84.f,joy)));
    add(Routine::Stars,1-alone,togetherTime*calm*(1.1f+1.7f*fond+2.6f*meet));
    add(Routine::Train,sleepy,togetherTime*calm*(.98f+4.8f*lazy));
}

