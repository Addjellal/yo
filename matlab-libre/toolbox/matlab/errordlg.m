function f = errordlg(message, titre, mode)
%ERRORDLG Boîte d'erreur.
%   F = ERRORDLG(MESSAGE) ouvre une boîte non modale qui montre MESSAGE avec
%   l'icône 'error' et un bouton OK, et rend son objet Figure. Le titre
%   par défaut est 'Error Dialog', le message 'This is the default error.', comme dans
%   MATLAB.
%   F = ERRORDLG(MESSAGE,TITRE) lui donne un titre.
%   F = ERRORDLG(MESSAGE,TITRE,MODE) : 'non-modal' (défaut) ; 'modal' et
%   'replace' remplacent la boîte de même titre ; une structure à champs
%   WindowStyle et Interpreter est acceptée aussi.
%
%   L'exécution continue pendant que la boîte est ouverte : UIWAIT(F)
%   attend qu'on la ferme. Sans bureau, le titre et le message s'écrivent
%   sur la sortie.
%
%   Exemple :
%      f = errordlg('Fichier introuvable', 'Lecture');
%      close(f)
%
%   Voir aussi MSGBOX, ERRORDLG, WARNDLG, HELPDLG, UIWAIT.
    if nargin < 1
        message = 'This is the default error.';
    end
    if nargin < 2 || isempty(titre)
        titre = 'Error Dialog';
    end
    reste = {};
    if nargin >= 3
        reste = {mode};
    end
    f = matlibre_boite('errordlg', char(titre), message, 'error', matlibre_mode_boite(reste));
end
