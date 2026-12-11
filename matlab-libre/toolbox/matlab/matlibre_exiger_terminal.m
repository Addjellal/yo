function matlibre_exiger_terminal(fonction)
%MATLIBRE_EXIGER_TERMINAL Lève une erreur sans terminal (interne).
%   MATLIBRE_EXIGER_TERMINAL(FONCTION) n'existe pas dans MATLAB : hors du
%   bureau, une boîte de dialogue modale se remplace par une question au
%   clavier si l'entrée est un terminal ; sinon (script en lot, entrée
%   redirigée), personne ne peut répondre, et la boîte lève
%   MatLibre:dialog:NoDisplay au lieu d'inventer une réponse.
%
%   Exemple :
%      try
%          matlibre_exiger_terminal('QUESTDLG');
%      catch e
%          e.identifier
%      end
%
%   Voir aussi QUESTDLG, INPUTDLG, UIGETFILE.
    if ~matlibre_terminal()
        error('MatLibre:dialog:NoDisplay', ...
              ['%s needs the MatLibre desktop or a terminal to ask its question: ' ...
               'there is no one to answer it.'], fonction);
    end
end
