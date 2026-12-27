"""Who speaks, and how. Every voice here is invented: it is designed from the words below, not copied from anybody.
Each mood is (extra direction, a line in that mood). That line becomes the reference the rest of the part is spoken from."""
CAST = {
 "alex": ("A 21-year-old man with a light, slightly husky tenor voice and a natural British accent. Dry, quick and self-mocking, like someone talking to a friend. Natural conversational film acting, close microphone, no announcer tone.", {
    "dry":   ("Deadpan and relaxed, throwing the jokes away.", "Right, so, I fell off the roof again. It's fine. I landed on a man's lunch, and we're both very sorry about it."),
    "soft":  ("Quiet, tired and sincere, almost under his breath, holding something back.", "I should have been there. I kept thinking I had more time, and then I didn't. I'm sorry."),
    "up":    ("Excited and out of breath, grinning, talking a bit too fast.", "Oh, that was brilliant! Did you see that? I went right over the bridge! I nearly died, but did you see it?"),
    "shout": ("Shouting over noise in the middle of a fight, strained and breathless but still cheeky.", "Hey! Over here! Yes, you, with the big shoulders! Pick on somebody who's paid for this!")}),
 "priya": ("A 22-year-old British Indian woman with a warm, clear, medium-low voice. Practical, sharp and affectionate, unimpressed by nonsense. Natural conversational film acting, close microphone.", {
    "calm":  ("Dry and level, with one eyebrow raised.", "You've been wearing that shirt since Tuesday, and I say this as your friend. Put it in the machine, and then sit down and eat something."),
    "worry": ("Worried and speaking quietly and quickly, trying to stay calm.", "Listen to me. There are more of them coming up the stairs, and I can't see where you are. Please just pick up.")}),
 "dez": ("A 22-year-old Black British man, a musician, with a deep, smooth, easy voice and a London accent. Warm and playful. Natural conversational film acting, close microphone.", {
    "up":    ("Amused and laid back, half laughing.", "No, no, hold on, man. You're telling me you climbed the whole building, and then you went and used the lift down?"),
    "hurt":  ("Hurt and serious, speaking slowly and quietly.", "I waited for you, man. I kept looking at the door. I don't want you to be sorry, I just want you to turn up.")}),
 "sam": ("A 63-year-old Nigerian British man, a night security guard, with a deep, gravelly, gentle voice. Tired, kind and unhurried. Natural film acting, close microphone.", {
    "kind":  ("Fatherly, with a small smile.", "Sit down, kid. You look like you haven't slept since the spring. I've got tea in the flask, and nobody comes past here until four.")}),
 "junie": ("A nine-year-old girl with a small, clear, blunt child's voice and a British accent. Serious and curious. Natural acting, close microphone.", {
    "plain": ("Matter-of-fact, as if everything is perfectly obvious.", "I'm not scared of the dark. I just don't like it when it's quiet as well. Do you want half of my sandwich?"),
    "shout": ("Shouting up at someone very far away, urgent and frightened.", "Hey! Up there! Look out! Somebody help him, he's falling, he's going to hit the ground!")}),
 "voss": ("A 60-year-old man, the head of a powerful company, with a rich, polished baritone and a refined British accent. Calm, precise and quietly superior. Measured film acting, close microphone.", {
    "calm":  ("Reasonable and smooth, every word chosen.", "I do understand your concern. But people have had a very long time to look after themselves, and I think we can all see how that turned out."),
    "crack": ("Frightened and out of breath, his polish gone, pleading.", "Please, you have to listen to me. I can't stop it from here. It isn't answering me any more. Please, hurry.")}),
 "weaver": ("A 58-year-old man with a low, soft, hoarse voice, slow and intimate, as if speaking right beside you. Educated, lonely and patient, and in constant pain. Restrained film acting, close microphone.", {
    "soft":  ("Gentle and unsettling, in no hurry at all.", "I have listened to this city for eleven years. I know who is awake at four in the morning. So are you, more often than you should be."),
    "grief": ("Pain breaking through, bitter, close to tears.", "I only wanted it to stop hurting. Nobody came. Year after year, nobody ever came down those stairs.")}),
 "gadfly": ("A 29-year-old man, a bounty hunter, with a rough, low, clipped voice and a northern English accent. Impatient, tired and blunt. Natural film acting, close microphone.", {
    "flat":  ("Bored and threatening, wasting no words.", "I've had nine jobs this month and you're the only one who talks. Turn round. Hands where I can see them. We're done here."),
    "hurt":  ("Guarded and quiet, admitting something he doesn't want to say.", "I never asked what was in the vans. I should have. She used to ring me every Sunday, and then one Sunday she didn't.")}),
 "glitch": ("A 24-year-old with a bright, high, fast, androgynous voice and a British accent. Theatrical, clever and brittle. Expressive film acting, close microphone.", {
    "glee":  ("Gleeful and mocking, bouncing from word to word.", "Oh, this is my favourite part! You press that button, and all the lights go out, and everybody screams! Go on, press it!"),
    "small": ("All the showing off gone, small, ashamed and quiet.", "I didn't think anybody was in there. I checked. I thought I checked. I keep going back over it and it never comes out different.")}),
 "park": ("A 41-year-old Korean British man with a soft, warm, weak voice. He is exhausted and has a dry throat, but he is steady and kind. Natural film acting, close microphone.", {
    "weak":  ("Hoarse, just woken up, hardly daring to hope.", "She's nine. She has a yellow coat, and she asks a lot of questions. Has anybody seen her? Please, has anybody seen her?")}),
 "hale": ("A 61-year-old woman, a university professor, with a dry, cultured, slightly shaky alto voice and an educated British accent. Natural film acting, close microphone.", {
    "guilt": ("Ashamed, choosing her words with difficulty.", "I signed what they put in front of me. I told myself it was an opportunity. One does tell oneself things.")}),
 "ilse": ("A 34-year-old woman, a crane driver, with a strong, husky voice and a light Scottish accent. Tough, direct and funny. Natural film acting, close microphone.", {
    "tough": ("Shaken but stubborn, covering it with a joke.", "I've been up this thing for twelve years, and I've never once been scared of it. So you can tell them I had something in my eye.")}),
 "tess": ("A 21-year-old woman, an engineering student, with a clear, slightly low, quick voice and a light Welsh accent. Honest, awkward and warm. Natural film acting, close microphone.", {
    "plain": ("Quiet and unsure at a sad event, talking to a stranger.", "Sorry, I don't really know anybody here. I only came because he used to save me a seat, and I never said thank you."),
    "shout": ("Shouting across a crowded hall, amazed, close to tears.", "Wait! Stop! Everybody, come here, quickly! It's really him! He's standing right there, I promise you!")}),
 "nia": ("An 18-year-old woman with a light, cheerful, ordinary voice and a northern English accent. Natural acting, as if on the phone.", {
    "phone": ("Casual on the phone to her brother, a bit distracted.", "Hiya, it's only me. I'm just making some tea. Give us a ring when you get this, yeah? Don't forget, all right?")}),
 "sentry": ("A 35-year-old man, a security guard speaking through a helmet radio. Flat, clipped, military and emotionless. Close microphone.", {
    "flat":  ("Cold and procedural.", "Control, this is unit four. The street is clear. We are moving to the next address now. Stand by.")}),
 "sentry2": ("A 40-year-old woman, a security guard speaking through a helmet radio. Low, hard, clipped and emotionless. Close microphone.", {
    "flat":  ("Cold and procedural.", "Control, this is unit nine. Nobody leaves this building until we have checked every name. Stand by.")}),
 "man": ("A 50-year-old man in the street, with a loud, cheerful, working-class London accent. Natural acting.", {
    "call":  ("Calling out to someone across the road.", "Oi, look at that! Up there, on the roof! Look at him go! You don't see that every day, do you?")}),
 "woman": ("A 28-year-old woman in the street, with a bright, friendly, modern British accent. Natural acting.", {
    "call":  ("Calling out, surprised and delighted.", "Oh my days, it's really him! Quick, quick, get your phone out! Hello! Up there! Hello!")}),
 "gran": ("A 76-year-old Nigerian British grandmother with a rich, commanding, warm voice. Natural acting.", {
    "call":  ("Scolding with great affection.", "You come down from there this minute! You'll catch your death! Have you eaten? He has not eaten, look at him!")}),
}
