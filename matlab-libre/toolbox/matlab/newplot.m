function cax = newplot()
%NEWPLOT Prépare la figure et l'axe à recevoir un nouveau tracé.
%   NEWPLOT fait ce que fait toute fonction de tracé avant de dessiner :
%   sous HOLD ON l'axe reste tel quel ; sinon ses tracés partent et ses
%   réglages reviennent à leur défaut, sauf sa place et son unité. On
%   l'appelle quand on écrit une fonction de tracé avec des fonctions qui
%   n'effacent rien, comme LINE, PATCH ou TEXT, pour qu'elle respecte HOLD
%   comme les autres.
%   NEWPLOT(AX) prépare l'axe AX au lieu de l'axe courant.
%   CAX = NEWPLOT(...) rend l'axe.
%
%   La propriété NextPlot décide. Celle de la figure d'abord : 'add' (le
%   défaut) la garde, 'new' en ouvre une autre, 'replacechildren' la vide
%   comme CLF, 'replace' comme CLF RESET. Celle de l'axe ensuite : 'replace'
%   (le défaut) fait CLA RESET, 'replacechildren' CLA, 'add' rien. Avec deux
%   axes des ordonnées, 'replace' ne touche que le côté actif, 'replaceall'
%   les deux.
%
%   Exemple :
%      function monTrace(x, y)
%          newplot;
%          line(x, y);
%          line(x, -y);
%      end
%
%   Voir aussi HOLD, CLA, GCA, CLF, LINE.
    matlibre_nouveau_trace();
    if nargout > 0
        cax = gca();
    end
end
