function [d, reglage] = matlibre_echelle_fleches(d, comptes)
%MATLIBRE_ECHELLE_FLECHES L'argument d'échelle de QUIVER et de QUIVER3.
%   Fonction interne : elle n'existe pas dans MATLAB. [D,REGLAGE] =
%   MATLIBRE_ECHELLE_FLECHES(D,COMPTES) retire de D l'échelle qui le
%   termine — un nombre, quand D a l'un des COMPTES d'éléments, ou 'off' — et
%   rend les propriétés qu'elle règle : AutoScaleFactor, ou AutoScale.
    reglage = {};
    if isempty(d)
        return;
    end
    if ischar(d{end}) || isstring(d{end})
        reglage = {'AutoScale', 'off'};
        d(end) = [];
    elseif any(numel(d) == comptes) && isscalar(d{end})
        if d{end} == 0
            reglage = {'AutoScale', 'off'};
        else
            reglage = {'AutoScaleFactor', d{end}};
        end
        d(end) = [];
    end
end
