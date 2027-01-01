function h = gcbh()
%GCBH La poignée du bloc courant.
%   H = GCBH rend la poignée du bloc dont GCB donne le chemin : celui dont
%   s'exécute un rappel, ou le code d'initialisation du masque. Elle vaut
%   -1 quand aucun bloc n'est courant.
%
%   Exemple :
%      bdclose('all');
%      new_system('regulateur');
%      add_block('built-in/Gain', 'regulateur/g', ...
%                'OpenFcn', 'vu = get_param(gcbh, ''Name'');');
%      open_system('regulateur/g');
%      evalin('base', 'vu')             % 'g'
%      gcbh()                           % -1 : plus aucun rappel
%      bdclose('all');
%
%   Voir aussi GCB, GCS, GETSIMULINKBLOCKHANDLE, GET_PARAM.
    h = -1;
    chemin = gcb();
    if ~isempty(chemin)
        h = getSimulinkBlockHandle(chemin);
    end
end
