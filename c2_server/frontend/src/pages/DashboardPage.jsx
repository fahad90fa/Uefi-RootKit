import { useState, useEffect } from 'react'
import { useNavigate } from 'react-router-dom'
import {
  Box, Grid, Card, CardContent, Typography, Chip,
  List, ListItem, ListItemText, Divider, LinearProgress
} from '@mui/material'
import {
  Devices, CheckCircle, Error, Warning, Terminal,
  Download, AccessTime
} from '@mui/icons-material'
import { useWebSocket } from '../context/WebSocketContext'
import axios from 'axios'
import { formatDistanceToNow } from 'date-fns'

function StatCard({ title, value, icon, color, subtitle }) {
  return (
    <Card className="neon-border" sx={{ background: 'rgba(21, 26, 47, 0.8)', height: '100%' }}>
      <CardContent>
        <Box sx={{ display: 'flex', alignItems: 'center', justifyContent: 'space-between', mb: 2 }}>
          <Typography variant="h6" sx={{ color: '#666', fontWeight: 600, fontSize: '0.9rem' }}>
            {title}
          </Typography>
          <Box sx={{ color, fontSize: 32 }}>
            {icon}
          </Box>
        </Box>
        <Typography variant="h3" sx={{ color, fontWeight: 700, mb: 1 }}>
          {value}
        </Typography>
        {subtitle && (
          <Typography variant="body2" sx={{ color: '#666' }}>
            {subtitle}
          </Typography>
        )}
      </CardContent>
    </Card>
  )
}

export default function DashboardPage() {
  const navigate = useNavigate()
  const { devices, beacons, commands, connected } = useWebSocket()
  const [recentActivity, setRecentActivity] = useState([])

  const connectedDevices = devices.filter(d => d.status === 'connected').length
  const disconnectedDevices = devices.filter(d => d.status === 'disconnected').length
  const deadDevices = devices.filter(d => d.status === 'dead').length

  const pendingCommands = commands.filter(c => c.status === 'pending').length
  const executedCommands = commands.filter(c => c.status === 'executed').length

  useEffect(() => {
    const activity = [
      ...beacons.slice(0, 5).map(b => ({
        type: 'beacon',
        text: `Device ${b.device_guid?.slice(0, 8)} sent beacon`,
        time: b.timestamp,
        color: '#00ff41'
      })),
      ...commands.slice(0, 5).map(c => ({
        type: 'command',
        text: `Command ${c.id} ${c.status}`,
        time: c.created_at,
        color: c.status === 'executed' ? '#00ff41' : '#ffaa00'
      }))
    ].sort((a, b) => new Date(b.time) - new Date(a.time)).slice(0, 10)

    setRecentActivity(activity)
  }, [beacons, commands])

  return (
    <Box sx={{ maxWidth: 1400, mx: 'auto' }}>
      <Box sx={{ mb: 4 }}>
        <Typography variant="h4" className="neon-text" sx={{ fontWeight: 700, mb: 1 }}>
          COMMAND & CONTROL DASHBOARD
        </Typography>
        <Typography variant="body1" sx={{ color: '#666' }}>
          Real-time monitoring of Tier-0 implant network
        </Typography>
      </Box>

      {!connected && (
        <Card sx={{ mb: 3, background: 'rgba(255, 170, 0, 0.1)', border: '1px solid #ffaa00' }}>
          <CardContent>
            <Box sx={{ display: 'flex', alignItems: 'center', gap: 2 }}>
              <Warning sx={{ color: '#ffaa00', fontSize: 32 }} />
              <Typography sx={{ color: '#ffaa00', fontWeight: 600 }}>
                WebSocket connection lost - Real-time updates unavailable
              </Typography>
            </Box>
          </CardContent>
        </Card>
      )}

      <Grid container spacing={3} sx={{ mb: 4 }}>
        <Grid item xs={12} sm={6} md={3}>
          <StatCard
            title="TOTAL DEVICES"
            value={devices.length}
            icon={<Devices />}
            color="#00ff41"
            subtitle={`${connectedDevices} connected`}
          />
        </Grid>
        <Grid item xs={12} sm={6} md={3}>
          <StatCard
            title="CONNECTED"
            value={connectedDevices}
            icon={<CheckCircle />}
            color="#00ff41"
            subtitle="Active implants"
          />
        </Grid>
        <Grid item xs={12} sm={6} md={3}>
          <StatCard
            title="DISCONNECTED"
            value={disconnectedDevices}
            icon={<Warning />}
            color="#ffaa00"
            subtitle="No recent beacons"
          />
        </Grid>
        <Grid item xs={12} sm={6} md={3}>
          <StatCard
            title="DEAD"
            value={deadDevices}
            icon={<Error />}
            color="#ff4444"
            subtitle="Likely removed"
          />
        </Grid>
      </Grid>

      <Grid container spacing={3}>
        <Grid item xs={12} md={6}>
          <Card className="neon-border" sx={{ background: 'rgba(21, 26, 47, 0.8)' }}>
            <CardContent>
              <Box sx={{ display: 'flex', alignItems: 'center', justifyContent: 'space-between', mb: 2 }}>
                <Typography variant="h6" sx={{ color: '#00ff41', fontWeight: 600 }}>
                  RECENT DEVICES
                </Typography>
                <Chip
                  label="VIEW ALL"
                  size="small"
                  onClick={() => navigate('/devices')}
                  sx={{ 
                    background: 'rgba(0, 255, 65, 0.2)',
                    color: '#00ff41',
                    cursor: 'pointer',
                    '&:hover': {
                      background: 'rgba(0, 255, 65, 0.3)',
                    }
                  }}
                />
              </Box>
              <Divider sx={{ borderColor: '#00ff41', mb: 2 }} />
              <List>
                {devices.slice(0, 5).map((device) => (
                  <ListItem
                    key={device.guid}
                    sx={{
                      cursor: 'pointer',
                      '&:hover': {
                        background: 'rgba(0, 255, 65, 0.1)',
                      }
                    }}
                    onClick={() => navigate(`/devices/${device.guid}`)}
                  >
                    <ListItemText
                      primary={
                        <Box sx={{ display: 'flex', alignItems: 'center', gap: 1 }}>
                          <Typography sx={{ color: '#00ff41', fontWeight: 600 }}>
                            {device.hostname || 'Unknown'}
                          </Typography>
                          <Chip
                            label={device.status?.toUpperCase()}
                            size="small"
                            sx={{
                              fontSize: '0.7rem',
                              height: 20,
                              background: device.status === 'connected' ? 'rgba(0, 255, 65, 0.2)' :
                                         device.status === 'disconnected' ? 'rgba(255, 170, 0, 0.2)' :
                                         'rgba(255, 68, 68, 0.2)',
                              color: device.status === 'connected' ? '#00ff41' :
                                     device.status === 'disconnected' ? '#ffaa00' : '#ff4444'
                            }}
                          />
                        </Box>
                      }
                      secondary={
                        <Typography sx={{ color: '#666', fontSize: '0.85rem' }}>
                          {device.ip_address} • {device.guid?.slice(0, 16)}...
                        </Typography>
                      }
                    />
                  </ListItem>
                ))}
                {devices.length === 0 && (
                  <Typography sx={{ color: '#666', textAlign: 'center', py: 4 }}>
                    No devices registered
                  </Typography>
                )}
              </List>
            </CardContent>
          </Card>
        </Grid>

        <Grid item xs={12} md={6}>
          <Card className="neon-border" sx={{ background: 'rgba(21, 26, 47, 0.8)' }}>
            <CardContent>
              <Box sx={{ display: 'flex', alignItems: 'center', justifyContent: 'space-between', mb: 2 }}>
                <Typography variant="h6" sx={{ color: '#00ff41', fontWeight: 600 }}>
                  RECENT ACTIVITY
                </Typography>
                <AccessTime sx={{ color: '#00ff41' }} />
              </Box>
              <Divider sx={{ borderColor: '#00ff41', mb: 2 }} />
              <List>
                {recentActivity.map((activity, idx) => (
                  <ListItem key={idx}>
                    <ListItemText
                      primary={
                        <Typography sx={{ color: activity.color, fontSize: '0.9rem' }}>
                          {activity.text}
                        </Typography>
                      }
                      secondary={
                        <Typography sx={{ color: '#666', fontSize: '0.8rem' }}>
                          {formatDistanceToNow(new Date(activity.time), { addSuffix: true })}
                        </Typography>
                      }
                    />
                  </ListItem>
                ))}
                {recentActivity.length === 0 && (
                  <Typography sx={{ color: '#666', textAlign: 'center', py: 4 }}>
                    No recent activity
                  </Typography>
                )}
              </List>
            </CardContent>
          </Card>
        </Grid>

        <Grid item xs={12} md={6}>
          <Card className="neon-border" sx={{ background: 'rgba(21, 26, 47, 0.8)' }}>
            <CardContent>
              <Box sx={{ display: 'flex', alignItems: 'center', justifyContent: 'space-between', mb: 2 }}>
                <Typography variant="h6" sx={{ color: '#00ff41', fontWeight: 600 }}>
                  COMMAND STATUS
                </Typography>
                <Terminal sx={{ color: '#00ff41' }} />
              </Box>
              <Divider sx={{ borderColor: '#00ff41', mb: 3 }} />
              <Box sx={{ mb: 3 }}>
                <Box sx={{ display: 'flex', justifyContent: 'space-between', mb: 1 }}>
                  <Typography sx={{ color: '#666', fontSize: '0.9rem' }}>
                    Pending: {pendingCommands}
                  </Typography>
                  <Typography sx={{ color: '#666', fontSize: '0.9rem' }}>
                    Executed: {executedCommands}
                  </Typography>
                </Box>
                <LinearProgress
                  variant="determinate"
                  value={commands.length > 0 ? (executedCommands / commands.length) * 100 : 0}
                  sx={{
                    height: 8,
                    borderRadius: 4,
                    background: '#151a2f',
                    '& .MuiLinearProgress-bar': {
                      background: 'linear-gradient(90deg, #00ff41 0%, #00cc33 100%)',
                    }
                  }}
                />
              </Box>
              <Typography variant="h4" sx={{ color: '#00ff41', textAlign: 'center', fontWeight: 700 }}>
                {commands.length}
              </Typography>
              <Typography sx={{ color: '#666', textAlign: 'center', mt: 1 }}>
                Total commands issued
              </Typography>
            </CardContent>
          </Card>
        </Grid>

        <Grid item xs={12} md={6}>
          <Card className="neon-border" sx={{ background: 'rgba(21, 26, 47, 0.8)' }}>
            <CardContent>
              <Box sx={{ display: 'flex', alignItems: 'center', justifyContent: 'space-between', mb: 2 }}>
                <Typography variant="h6" sx={{ color: '#00ff41', fontWeight: 600 }}>
                  BEACON STATUS
                </Typography>
                <Download sx={{ color: '#00ff41' }} />
              </Box>
              <Divider sx={{ borderColor: '#00ff41', mb: 3 }} />
              <Typography variant="h4" sx={{ color: '#00ff41', textAlign: 'center', fontWeight: 700 }}>
                {beacons.length}
              </Typography>
              <Typography sx={{ color: '#666', textAlign: 'center', mt: 1, mb: 3 }}>
                Beacons received
              </Typography>
              {beacons.length > 0 && (
                <Typography sx={{ color: '#666', textAlign: 'center', fontSize: '0.85rem' }}>
                  Last beacon: {formatDistanceToNow(new Date(beacons[0].timestamp), { addSuffix: true })}
                </Typography>
              )}
            </CardContent>
          </Card>
        </Grid>
      </Grid>
    </Box>
  )
}
