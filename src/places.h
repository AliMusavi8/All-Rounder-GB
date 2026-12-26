#pragma once
#include "tour.h"

namespace tour {
enum Activity { Sport, Workshop, Photograph, Postcard, Battle };
struct Place {
    const char *name, *district;
    int x, y, previous;
    Activity activity;
    int kind, host;
    const char *guide, *quest, *invitation, *memory;
};
// Positions are on a stylised travel map. These are adventure links, not road directions.
constexpr Place places[] = {
    {"Naltar Valley", "Gilgit", 86, 78, -1, Sport, 3, 10, "Hina", "Ski the slalom",
     "First winter in GB, Leo? We train on the slopes of Naltar. Try my course. Keep your skis between the "
     "flags!",
     "Hina showed me how to turn on snow. Now I know why the skiers come to this forested valley."},
    {"Phander Valley", "Ghizer", 52, 65, 0, Photograph, 0, 12, "Mina", "Photograph trout",
     "Sit here by the Ghizer River. When trout leap, the surface of the blue water breaks into rings. Can "
     "you photograph three?",
     "Mina found a quiet spot by the river. We left the fish in the water and took home three pictures."},
    {"Shandur Pass", "Ghizer", 19, 49, 1, Sport, 2, 10, "Hina", "Play freestyle polo",
     "At the Shandur festival, teams from Gilgit and Chitral play freestyle polo. Borrow my pony and try "
     "three shots at goal.",
     "When the mallet hit the ball, the whole field cheered. I can still hear the festival crowd up on the "
     "pass."},
    {"Rakaposhi Viewpoint", "Nagar", 128, 85, -1, Postcard, 0, 5, "Rafi", "Mend the panorama",
     "I promised my sister a panorama of Rakaposhi. A gust swept the pieces off my tea stall! Could you line "
     "up the snowy ridges?",
     "Rafi poured me namkeen chai, a salty tea. His sister will get a whole mountain in the post."},
    {"Baltit Fort", "Hunza", 137, 53, 3, Workshop, 0, 11, "Amin", "Fit the carvings",
     "Baltit was a royal home above Karimabad. Help me line up the carvings for a model of its timber "
     "balcony.",
     "Amin showed me the wooden balconies up close. Skilled hands restored the old fort so visitors like me "
     "can see it today."},
    {"Altit Fort", "Hunza", 168, 64, 4, Workshop, 1, 4, "Laila", "Echo the drums",
     "Musicians in Altit share the music of these valleys with new players. The drummers have come to the "
     "fort. Copy their five beats!",
     "A tall tower, a garden and three drums. Laila taught me to listen for a whole phrase before playing it "
     "back."},
    {"Attabad Lake", "Hunza", 195, 48, 5, Sport, 0, 5, "Yasin", "Row for lake stars",
     "Our boats carry visitors across Attabad's turquoise water. Help me gather five floating stars for "
     "tonight's lanterns.",
     "Yasin steered by the shape of the cliffs. I steered by the stars on the water. We both got to the "
     "jetty!"},
    {"Hussaini Suspension Bridge", "Hunza", 221, 39, 6, Sport, 1, 10, "Hina", "Cross the bridge",
     "Look at those wooden planks hanging from cables over the river. On this little trial bridge, time each "
     "step to the sway.",
     "I could see the river between the planks. From the far end, the sharp peaks near Passu looked close "
     "enough to touch."},
    {"Passu Cones", "Hunza", 248, 22, 7, Battle, 4, 12, "Mina", "Duel the Pinnacle Imp",
     "See those pointed peaks? The Pinnacle Imp thinks they're its crown. Win a friendly duel to get my "
     "hiking poles back!",
     "Mina sketched the jagged line of the Passu Cones. Pip added two little horns. The imp was delighted."},
    {"Khunjerab Pass", "Hunza", 293, 19, 8, Battle, 7, 11, "Amin", "Face the Pass Sentinel",
     "The high road reaches the border with China here. The Pass Sentinel challenges every visitor who wants "
     "a summit stamp. Ready?",
     "From the fort gardens to a treeless pass. Amin traced the Karakoram Highway on my map all the way back "
     "down."},
    {"Fairy Meadows", "Diamer", 79, 148, -1, Photograph, 1, 12, "Mina", "Track a soaring eagle",
     "That's Nanga Parbat above the meadow. Watch the sky for my favourite eagle. Get three shots as it "
     "turns in the mountain air.",
     "I came for the mountain. I stayed to watch an eagle glide past the north face of Nanga Parbat."},
    {"Rama Lake", "Astore", 114, 176, 10, Postcard, 1, 3, "Karim", "Restore the reflection",
     "I made a picture of Rama Lake for my grandson. Pip shuffled the strips! Match the pines with their "
     "reflections in the water.",
     "Karim's grandson held the picture upside down. He said the mountains under the water looked just as "
     "real."},
    {"Deosai National Park", "Skardu / Astore", 167, 184, 11, Photograph, 2, 12, "Mina", "Wildlife survey",
     "Himalayan brown bears and marmots live on these high plains. Use my long lens to record the animals "
     "from a distance.",
     "A marmot called and a bear crossed the flowers. Mina entered our photos in her wildlife log. We left "
     "the meadow undisturbed."},
    {"Skardu Valley", "Skardu", 220, 151, -1, Workshop, 2, 13, "Zohra", "Cook a bowl of balay",
     "Welcome to my kitchen in Skardu! After a walk above the Indus, nothing beats balay. Help me make this "
     "noodle soup.",
     "Zohra put broth, goat meat and noodles in the pot. I got the first steaming bowl. Pip got my apron."},
    {"Shangrila Resort", "Skardu", 189, 140, 13, Postcard, 2, 4, "Rida", "Piece together the lake",
     "Shangrila sits on Lower Kachura Lake. I cut up my picture for a guessing game. Can you put the red "
     "roofs back in place?",
     "The water doubled every red roof. Rida marked two lakes on my map. This is Lower Kachura, and Upper "
     "Kachura lies beyond."},
    {"Upper Kachura Lake", "Skardu", 158, 124, 14, Battle, 5, 12, "Mina", "Catch the Mirror Wisp",
     "The water here is so clear you can see down to the stones. A wisp has stolen every reflection. Can you "
     "win them back?",
     "The pines appeared in the water again, followed by my face and a very surprised ibex."},
    {"Katpana Cold Desert", "Skardu", 222, 183, 13, Battle, 6, 5, "Rafi", "Outwit the Dune Owl",
     "A desert this high can get very cold. The Dune Owl buried our festival pennants beneath the sand. Beat "
     "it in a spar!",
     "Rafi and I shook the last sand out of the pennants. I never expected to see dunes and snowy peaks "
     "together."},
    {"Shigar Valley", "Skardu", 248, 117, 13, Workshop, 3, 11, "Amin", "Build a model wall",
     "Shigar Fort uses local stone and timber. I'm building a little model for the school. Help me fit the "
     "layers together.",
     "We built a wall in miniature. Amin showed me where a great rock forms part of the fort itself."},
    {"Khaplu Valley and Khaplu Fort", "Ghanche", 291, 141, 17, Workshop, 4, 13, "Zohra", "Palace pairs",
     "Welcome to Khaplu Palace in the Shyok valley. Match the pictures from our travels and I'll sign the "
     "palace page of your book.",
     "The old royal residence is also called Khaplu Fort. In its courtyard, Zohra and I traded stories about "
     "our homes."}};
static_assert(sizeof(places) / sizeof(Place) == count);
} // namespace tour
