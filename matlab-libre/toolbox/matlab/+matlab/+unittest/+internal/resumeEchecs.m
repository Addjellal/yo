function texte = resumeEchecs(s)
%RESUMEECHECS Le résumé « Failure Summary » d'une session (interne).
%   TEXTE = matlab.unittest.internal.resumeEchecs(SESSION) écrit une ligne
%   par test en échec ou incomplet, avec ses raisons ; vide s'il n'y en a
%   pas.
%
%   Exemple :
%      s = matlab.unittest.internal.Session(matlab.unittest.Test.empty(1, 0), {});
%      isempty(matlab.unittest.internal.resumeEchecs(s))    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.DIAGNOSTICSOUTPUTPLUGIN.
    texte = '';
    rangs = find(s.Echoue | s.Incomplet);
    if isempty(rangs)
        return;
    end
    noms = arrayfun(@(t) t.Name, s.Suite(rangs), 'UniformOutput', false);
    largeurNom = max(cellfun(@numel, noms)) + 2;
    largeurRaison = 0;
    for i = rangs
        largeurRaison = max([largeurRaison, cellfun(@numel, s.Raisons{i})]);
    end
    largeur = largeurNom + largeurRaison + 22;
    texte = sprintf('Failure Summary:\n\n     %s%s\n    %s\n', completer('Name', largeurNom), ...
                    'Failed  Incomplete  Reason(s)', repmat('=', 1, largeur));
    for k = 1:numel(rangs)
        i = rangs(k);
        if k > 1
            texte = [texte sprintf('    %s\n', repmat('-', 1, largeur))]; %#ok<AGROW>
        end
        marques = {'      ', '          '};
        if s.Echoue(i)
            marques{1} = '  X   ';
        end
        if s.Incomplet(i)
            marques{2} = '    X     ';
        end
        raisons = s.Raisons{i};
        if isempty(raisons)
            raisons = {''};
        end
        texte = [texte sprintf('     %s%s  %s  %s\n', completer(noms{k}, largeurNom), ...
                               marques{1}, marques{2}, raisons{1})]; %#ok<AGROW>
        for r = 2:numel(raisons)
            texte = [texte sprintf('     %s%s\n', blanks(largeurNom + 20), ...
                                   raisons{r})]; %#ok<AGROW>
        end
    end
    texte = [texte newline];
end

function s = completer(texte, largeur)
    s = [texte blanks(max(0, largeur - numel(texte)))];
end
