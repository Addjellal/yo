function chemin = gcb(systeme)
%GCB Le bloc courant.
%   GCB rend le chemin du bloc courant. Pendant que s'exécute un rappel
%   d'un bloc — InitFcn, CopyFcn, OpenFcn... — c'est ce bloc ; pendant le
%   code d'initialisation d'un masque, le bloc masqué. Hors de là et de
%   l'éditeur, aucun bloc n'est choisi : GCB rend un texte vide.
%   GCB(SYSTEME) rend le bloc courant dans SYSTEME : le bloc lui-même s'il
%   y est, ou celui des blocs de SYSTEME qui le contient.
%
%   Exemple :
%      bdclose('all');
%      new_system('regulateur');
%      add_block('built-in/Gain', 'regulateur/g', 'OpenFcn', 'ouvert = gcb;');
%      open_system('regulateur/g');
%      evalin('base', 'ouvert')         % 'regulateur/g'
%      isempty(gcb())                   % vrai : plus aucun rappel
%      bdclose('all');
%
%   Voir aussi GCBH, GCS, BDROOT, GETFULLNAME.
    etat = matlibre_sl_masque('courant');
    chemin = etat.bloc;
    if nargin < 1 || isempty(chemin)
        return
    end
    systeme = [char(systeme) '/'];
    if ~strncmp(chemin, systeme, numel(systeme))
        chemin = '';
        return
    end
    suite = find(chemin(numel(systeme) + 1:end) == '/', 1);
    if ~isempty(suite)
        chemin = chemin(1:numel(systeme) + suite - 1);
    end
end
